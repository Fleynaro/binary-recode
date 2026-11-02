# Function CodeLens and Layout Editor Improvements

## Task Statement

Fix the generated-source CodeLens placement so function actions render above the function declaration. Fix generated global layout member labels so they show the global's actual name instead of an internal Symbols:<id> fallback. Add an entity-kind filter to the layout editor's search. The user provided two screenshots: the first shows the function filler_engine_a(void) with “Edit Source | Create Tests | Edit Function | Show Listing | Go to References | Go to Declaration” rendered below the declaration and requests those actions above it. The second shows the generated layout editor for globals/default.h, where member rows display labels such as “global · Symbols:1300 · declaration”; the source pane shows a recode-global marker with id Symbols:1300 followed by the declaration extern void_t *__imp_GetCurrentProcessId;, indicating the actual name should be shown. The user also requested a search filter by entity type in the layout editor.

## Execution Timeline

- 2026-11-02 17:29:04 UTC — Began the task and created this report before inspecting the frontend checkout.

## Implementation Details

- Pending inspection and implementation.

## Problems and Resolutions

- None encountered so far.

## Validation

- Pending. Follow the repository's frontend change completion requirements: run focused checks, then launch pnpm run dev:extension:real:ready from the frontend checkout.

## Performance and Process Reflection

- Task start: 2026-11-02 17:29:04 UTC UTC. Record duration, editing/investigation/build/test/launch times, command counts, and any retries before completion.

## Final Outcome

- Pending.

