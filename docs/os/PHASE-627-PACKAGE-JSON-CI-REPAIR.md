# Build gate repair — package.json

The ISO build and npm-based CI jobs were failing at `npm ci` because the final entry in the package scripts object had a trailing comma. This patch removes that invalid comma and registers the two Phase 623 ELF loader test commands already present on main. Phase 624's transaction test command will be added with its implementation PR after that file is merged.

Validation performed before commit: parsed the complete edited file with strict JSON.parse. CI must still confirm npm ci and the test commands on GitHub runners.
