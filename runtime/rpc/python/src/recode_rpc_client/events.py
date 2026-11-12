"""Bounded async subscriptions to the runtime's HTTP notification replay feed."""

from __future__ import annotations

import asyncio
from collections.abc import AsyncIterator
from dataclasses import dataclass
from typing import Protocol

from recode_rpc_client.errors import EventGapError, ReCodeClientError, TransportError
from recode_rpc_client.models._generated import (
    NotificationsNextParams,
    NotificationsNextResult,
    NotificationsNextResultEventsItemVariant1,
    NotificationsNextResultEventsItemVariant2,
    NotificationsNextResultEventsItemVariant3,
    NotificationsNextResultEventsItemVariant4,
    NotificationsNextResultEventsItemVariant5,
)

type NotificationEvent = (
    NotificationsNextResultEventsItemVariant1
    | NotificationsNextResultEventsItemVariant2
    | NotificationsNextResultEventsItemVariant3
    | NotificationsNextResultEventsItemVariant4
    | NotificationsNextResultEventsItemVariant5
)
type _QueueItem = NotificationEvent | ReCodeClientError | None


class _NotificationRpc(Protocol):
    """The generated lower-level notification poll method consumed by the subscription hub."""

    async def next(self, params: NotificationsNextParams) -> NotificationsNextResult:
        """Fetch one bounded notification page from the runtime."""
        ...


@dataclass(slots=True)
class _Subscriber:
    """One consumer queue with a fixed memory bound."""

    queue: asyncio.Queue[_QueueItem]


class NotificationSubscription(AsyncIterator[NotificationEvent]):
    """One async context-managed iterator over notifications from the active client.

    Args:
        hub: Shared per-client polling hub that owns the remote cursor and local fan-out.
    """

    def __init__(self, hub: NotificationClient) -> None:
        self._hub = hub
        self._subscriber: _Subscriber | None = None

    async def __aenter__(self) -> NotificationSubscription:
        """Start or join the client's bounded notification poller."""
        if self._subscriber is not None:
            raise RuntimeError("This notification subscription is already open")
        self._subscriber = await self._hub.register()
        return self

    async def __aexit__(self, exc_type: object, exc: object, traceback: object) -> None:
        """Release this iterator and stop the shared poller when the last consumer exits."""
        await self.aclose()

    def __aiter__(self) -> NotificationSubscription:
        """Return this object as its own asynchronous iterator."""
        return self

    async def __anext__(self) -> NotificationEvent:
        """Wait for the next event or raise an explicit gap/transport failure."""
        if self._subscriber is None:
            raise RuntimeError(
                "Open a notification subscription with `async with` before iteration"
            )
        item = await self._subscriber.queue.get()
        if item is None:
            raise StopAsyncIteration
        if isinstance(item, ReCodeClientError):
            raise item
        return item

    async def aclose(self) -> None:
        """Release this subscription without closing the owning ReCode client."""
        subscriber = self._subscriber
        self._subscriber = None
        if subscriber is not None:
            await self._hub.unregister(subscriber)


class NotificationClient:
    """Owns one HTTP poll loop per ReCode client and fans events into bounded local queues.

    Args:
        rpc: Typed RPC facade used to call `notifications/next`.
        queue_size: Maximum queued event count retained for each local subscriber.
    """

    def __init__(self, rpc: _NotificationRpc, *, queue_size: int = 128) -> None:
        self._rpc = rpc
        self._queue_size = queue_size
        self._records: dict[int, _Subscriber] = {}
        self._next_subscriber_id = 0
        self._cursor: str | None = None
        self._poll_task: asyncio.Task[None] | None = None
        self._closing = False
        self._subscription_lock = asyncio.Lock()

    def subscribe(self) -> NotificationSubscription:
        """Create a subscription that begins at the current runtime tail.

        Returns:
            A context-managed async iterator. The remote handshake occurs on context entry.
        """
        return NotificationSubscription(self)

    async def close(self) -> None:
        """Stop the per-client poll task and wake every local subscriber."""
        self._closing = True
        task = self._poll_task
        self._poll_task = None
        if task is not None:
            task.cancel()
            try:
                await task
            except asyncio.CancelledError:
                pass
        for subscriber in tuple(self._records.values()):
            self._enqueue(subscriber, None)
        self._records.clear()

    async def register(self) -> _Subscriber:
        async with self._subscription_lock:
            if self._closing:
                raise RuntimeError("The ReCode client is closing")
            if self._poll_task is None:
                checkpoint = await self._rpc.next(NotificationsNextParams(waitMs=0, limit=1))
                self._cursor = checkpoint.next_sequence
                self._poll_task = asyncio.create_task(
                    self._poll(), name="recode-rpc-notification-poll"
                )
            self._next_subscriber_id += 1
            subscriber_id = self._next_subscriber_id
            subscriber = _Subscriber(asyncio.Queue(maxsize=self._queue_size))
            self._records[subscriber_id] = subscriber
            return subscriber

    async def unregister(self, subscriber: _Subscriber) -> None:
        subscriber_id = next(
            (key for key, value in self._records.items() if value is subscriber), None
        )
        if subscriber_id is None:
            return
        self._records.pop(subscriber_id, None)
        if not self._records and self._poll_task is not None:
            task = self._poll_task
            self._poll_task = None
            task.cancel()
            try:
                await task
            except asyncio.CancelledError:
                pass

    async def _poll(self) -> None:
        backoff_seconds = 0.1
        while self._records and not self._closing:
            try:
                page = await self._rpc.next(
                    NotificationsNextParams(afterSequence=self._cursor, waitMs=500, limit=64)
                )
                if page.gap:
                    self._broadcast_error(
                        EventGapError(
                            f"The ReCode notification cursor fell behind retained events; "
                            f"oldest available sequence is {page.oldest_available_sequence}. "
                            "Re-read affected backend state before continuing."
                        )
                    )
                    return
                for event in page.events:
                    self._broadcast(event)
                    self._cursor = event.sequence
                if not page.events:
                    self._cursor = page.next_sequence
                backoff_seconds = 0.1
            except asyncio.CancelledError:
                raise
            except TransportError as error:
                self._broadcast_error(error)
                await asyncio.sleep(backoff_seconds)
                backoff_seconds = min(backoff_seconds * 2, 1.0)
            except ReCodeClientError as error:
                self._broadcast_error(error)
                return

    def _broadcast(self, event: NotificationEvent) -> None:
        for subscriber in tuple(self._records.values()):
            if subscriber.queue.full():
                self._enqueue(
                    subscriber,
                    EventGapError("The local event queue is full; re-read backend state."),
                )
                continue
            subscriber.queue.put_nowait(event)

    def _broadcast_error(self, error: ReCodeClientError) -> None:
        for subscriber in tuple(self._records.values()):
            self._enqueue(subscriber, error)

    @staticmethod
    def _enqueue(subscriber: _Subscriber, item: _QueueItem) -> None:
        if subscriber.queue.full():
            try:
                subscriber.queue.get_nowait()
            except asyncio.QueueEmpty:
                pass
        subscriber.queue.put_nowait(item)
