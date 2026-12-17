#pragma once

// Shows the portrait home screen (app picker).
void launcherShow();

// Back to the home screen from any app (also resets the screen to portrait).
void launcherHome();

// Full-screen avatar layer (shown at boot); a tap goes to the home screen.
void launcherShowAvatar();

// Brings the avatar back when the home screen is left alone. Call from loop().
void launcherUpdate();
