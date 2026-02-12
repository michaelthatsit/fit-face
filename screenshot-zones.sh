#!/bin/bash
# Take screenshots for each zone (0-5) using demo mode
set -e

mkdir -p screenshots

for zone in 0 1 2 3 4 5; do
  echo "=== Zone $zone ==="

  # Clean and build with demo flag
  pebble clean
  CFLAGS="-DDEMO_ZONE=$zone" pebble build

  # Install on emulator
  pebble install --emulator emery

  # Wait for app to start and render
  sleep 3

  # Take screenshot
  pebble screenshot --emulator emery --scale 1 --no-open "screenshots/zone-${zone}.png"

  echo "Saved screenshots/zone-${zone}.png"
done

echo "Done! Screenshots saved in screenshots/"
