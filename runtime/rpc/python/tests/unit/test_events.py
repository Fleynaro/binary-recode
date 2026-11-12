"""Unit coverage for bounded notification iteration and explicit event-gap reporting."""

from __future__ import annotations

import asyncio
import unittest
from typing import cast

from recode_rpc_client.errors import EventGapError
from recode_rpc_client.events import NotificationClient
from recode_rpc_client.models._generated import (
    NotificationsNextParams,
    NotificationsNextResult,
    NotificationsNextResultEventsItemVariant1,
    NotificationsNextResultEventsItemVariant1Params,
)


class FakeNotificationRpc:
    """Returns one handshake and one deterministic event page without HTTP I/O."""

    def __init__(self, *, gap: bool = False) -> None:
        self.calls = 0
        self.ready = asyncio.Event()
        self.gap = gap

    async def next(self, params: NotificationsNextParams) -> NotificationsNextResult:
        """Record a typed poll and expose one new event or an explicit retention gap."""
        self.calls += 1
        if params.after_sequence is None:
            return NotificationsNextResult(
                events=[], nextSequence="10", timedOut=False, gap=False, oldestAvailableSequence="1"
            )
        await self.ready.wait()
        self.ready.clear()
        if self.gap:
            return NotificationsNextResult(
                events=[], nextSequence="14", timedOut=False, gap=True, oldestAvailableSequence="14"
            )
        return NotificationsNextResult(
            events=[
                NotificationsNextResultEventsItemVariant1(
                    sequence="11",
                    method="source/changed",
                    params=NotificationsNextResultEventsItemVariant1Params(
                        changedFiles=["recode/types/example.h"],
                        removedFiles=[],
                        invalidatedFiles=[],
                        sourceVersion=2,
                    ),
                )
            ],
            nextSequence="11",
            timedOut=False,
            gap=False,
            oldestAvailableSequence="1",
        )


class NotificationSubscriptionTests(unittest.IsolatedAsyncioTestCase):
    """Ensure clients share one poller and surface both events and retention loss."""

    async def test_subscribers_share_the_poller_and_receive_typed_event(self) -> None:
        """Two local subscriptions share one HTTP poll loop and receive the same event."""
        rpc = FakeNotificationRpc()
        notifications = NotificationClient(rpc)
        first = notifications.subscribe()
        second = notifications.subscribe()
        async with first, second:
            await asyncio.sleep(0)
            self.assertEqual(rpc.calls, 2, "one handshake and one shared long poll are expected")
            rpc.ready.set()
            first_event = await asyncio.wait_for(anext(first), timeout=1)
            second_event = await asyncio.wait_for(anext(second), timeout=1)
            self.assertEqual(first_event.method, "source/changed")
            source_event = cast(NotificationsNextResultEventsItemVariant1, first_event)
            self.assertEqual(source_event.params.changed_files, ["recode/types/example.h"])
            self.assertEqual(second_event.sequence, "11")
        await notifications.close()

    async def test_server_gap_raises_instead_of_silently_skipping_events(self) -> None:
        """A gap page is delivered as EventGapError to every local consumer."""
        rpc = FakeNotificationRpc(gap=True)
        notifications = NotificationClient(rpc)
        subscription = notifications.subscribe()
        async with subscription:
            rpc.ready.set()
            with self.assertRaises(EventGapError):
                await asyncio.wait_for(anext(subscription), timeout=1)
        await notifications.close()


if __name__ == "__main__":
    unittest.main()
