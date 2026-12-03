#ifndef DISPLAY_H
#define DISPLAY_H

class Display {
public:
    void begin();
    void showHomeScreen(int appIndex);
    void showTouchFeedback(bool left, bool visible);
    void showWandelgekkiesScreen();
};

#endif
