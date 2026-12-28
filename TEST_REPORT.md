# Test report — PultOrganizatora

Date: 2026-12-28

## Verification performed

- Inspected the project source, CMake configuration, GitHub Actions workflow and documentation.
- Checked that all project filenames use ASCII characters; there are no Cyrillic filenames in the package.
- Parsed the GitHub Actions YAML and verified that the `build` job is present.
- Checked the DOCX package archive for internal ZIP corruption; the document opens as a valid DOCX package.
- Checked C++ source delimiter balance and verified that all 53 GUI action callback targets have corresponding methods.
- Ran five rule-level interval checks for partial overlap, containment, contained intervals, touching endpoints and separate intervals. The overlap predicate used in the source handles these cases as intended.
- Reviewed the booking, shift assignment, request dashboard, lost-item return, report-filter and JSON persistence code paths.

## Code fixes made during review

1. A shift now requires a room as well as a site, name and valid time interval.
2. Editing the time of a shift checks all volunteers already assigned to it; an edit that would create a conflict with another shift is rejected.
3. A position cannot be removed from a shift while volunteers remain assigned to that position. Empty position lines are synchronized after a shift edit.
4. A second assignment record for the same shift is rejected.
5. A broken equipment item cannot be booked by creating or copying a booking.
6. The help-request form requires a room, preserves a valid room selection when possible and keeps the completion checkbox synchronized with the fixed status list.
7. Historical expected dates are no longer clamped to the last 24 hours when an old request is edited.
8. The booking report contains bookings for sites and rooms only; equipment is shown in its separate report.
9. Deletion of a site, room, volunteer or employee is blocked while other records still reference it.
10. Failed JSON writes are reported instead of being presented as successful saves. Failed saving on close gives the user a chance to correct the problem.

## Verification not performed

- Qt 6 development libraries (`Qt6Config.cmake` / `Qt6Widgets`) are not installed in the current Linux environment.
- CMake configuration was attempted and stopped at `find_package(Qt6 6.5)` because Qt 6 is missing. `apt-get update` did not complete before timeout, so Qt could not be installed here.
- The GUI has not been launched, and a Windows executable has not been produced or executed in this environment.
- GitHub Actions must still be run to verify MSVC compilation and Qt deployment.

## Required Windows smoke test

1. Launch `PultOrganizatora.exe` from the complete deployed package, not by copying the EXE alone.
2. Add a site, room and equipment item; close/reopen the app and confirm persistence.
3. Book a room, attempt a second overlapping booking (must be rejected), then test a non-overlapping interval (must be accepted).
4. Mark equipment as faulty and confirm it cannot be booked, including by copying an old booking.
5. Assign one volunteer to a shift; attempt to assign the same volunteer to an overlapping shift (must be rejected).
6. Edit an already assigned shift so it overlaps another shift; the edit must be rejected.
7. Create new, urgent, overdue and unassigned requests; verify dashboard ordering, colors, filters, phone auto-fill and opening a request.
8. Create a found item, return it to its owner and verify the date/person fields and the unreturned-items report.
9. Verify all four reports and their filters.
10. Close and reopen the app; confirm all test records and states remain.
