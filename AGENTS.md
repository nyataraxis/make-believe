# Project instructions

## Manual PowerShell launches

- Rule: Give each manual audio diagnostic as a self-contained single-line command, and tell the user to press Enter after pasting it.
- Why: Pasted commands must work regardless of how the terminal handles newlines or the end of clipboard text.
- How to apply: Quote the absolute executable path and all endpoint IDs. Put arguments inline and avoid variables shared between separate code blocks.
