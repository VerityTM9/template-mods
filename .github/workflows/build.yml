name: Build Geode Mod

on:
  push:
    branches: [ main ]
  workflow_dispatch:

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - name: Checkout repository
        uses: actions/checkout@v4

      - name: Prepare mod files
        run: |
          rm -rf minimal
          cp -r default/* .
          rm -rf default

      - name: Build the mod
        uses: geode-sdk/build-geode-mod@main
        with:
          target: Android64

      - name: Upload .geode file
        uses: actions/upload-artifact@v4
        with:
          name: FullOfficialLevels-Android64
          path: build/*.geode
