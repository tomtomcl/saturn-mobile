#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
if ! command -v xcodebuild >/dev/null || ! xcodebuild -showsdks 2>/dev/null | grep -q iphonesimulator; then
  echo 'Full Xcode with the iOS SDK is required. This is an unsigned source project, not a phone installer.'
  exit 1
fi
echo 'Open the Xcode project to set your Apple signing team before building to your real iPhone.'
xcodebuild -project SaturnMobile.xcodeproj -scheme 'Saturn Mobile' -configuration Debug -destination 'generic/platform=iOS Simulator' -derivedDataPath build CODE_SIGNING_ALLOWED=NO build
