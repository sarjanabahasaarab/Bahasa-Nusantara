# Build gate repair — package.json

The ISO build and npm-based CI jobs were failing at `npm ci` because the final entry in the package scripts object had a trailing comma. This patch removes that invalid comma and registers the Phase 623/624 ELF loader test commands.

Validation performed before commit: parsed the complete edited file with strict JSON.parse. CI must still confirm npm ci and the test commands on GitHub runners.
