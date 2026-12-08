# Pick Path Verify

Audit a recorded warehouse pick route against a directed aisle map. The report separates a legitimate detour from a move that wasn't allowed or a pick stop never observed. Distances are checked against the shortest usable path **for each leg in the supplied pick order**, not against a newly optimized picking order.

## Run

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror pick.cpp -o /tmp/pick-path-verify
/tmp/pick-path-verify examples/shift.txt
python3 test_cli.py
```

The example reports 19 metres walked versus 10 shortest between racks, then flags the isolated cage as missing and unreachable. This is intentional and exits 1.

## Scenario format

- `aisle FROM TO DISTANCE`: one directed, open aisle; integer distance 1–1,000,000,000. Reverse travel requires its own line. Leave closed aisles out.
- `node NAME`: optional standalone location; all aisle endpoints are nodes automatically.
- `pick NAME`: required stop, in order. Repeated picks require separate recorded visits.
- `walk NAME`: observed location, in order. The first location determines the start. Consecutive visits must follow a declared edge; the tool does not infer missing intermediate visits.

Names are case-sensitive whitespace-free tokens, at most 64 bytes. Lines may contain comments beginning with `#`. All distances must use the same unit. Exit 0 means the route is usable as submitted (a detour is informational), 1 means missing pick, unreachable leg or invalid movement, and 2 means malformed input. If a leg can't be measured reliably, it is reported as `walked=unknown` rather than a fabricated distance. The checker cannot infer closures, permissions, congestion or obstacles missing from the supplied map and must not substitute for warehouse safety procedures. A walk may include additional stops after the last pick; those edges are still validated, but no return-to-start leg is required unless specified.

## License

MIT.
