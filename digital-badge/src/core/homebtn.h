#pragma once

// BOOT button (GPIO 0, free after boot) = go home. Returns true once per press. Call from loop().
bool homeButtonPressed();
