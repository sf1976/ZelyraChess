# ZelyraChess screenshots

The PNG files are captures of the actual Qt widgets used by ZelyraChess. The main-window images are 1440 × 900 and show a sample game, paired White/Black notation, the board, and responsive text-labeled engine actions in light and dark themes. The position-editor image shows the graphical SVG-piece editor and its FEN controls.

Recreate the main window captures from a Debug build:

```sh
QT_QPA_PLATFORM=offscreen \
ZELYRACHESS_SCREENSHOT_PATH="$PWD/docs/screenshots/zelyrachess-main.png" \
build/zelyra-debug/board_tests captureDocumentationScreenshot

QT_QPA_PLATFORM=offscreen \
ZELYRACHESS_SCREENSHOT_THEME=dark \
ZELYRACHESS_SCREENSHOT_PATH="$PWD/docs/screenshots/zelyrachess-main-dark.png" \
build/zelyra-debug/board_tests captureDocumentationScreenshot
```

Recreate the position editor capture:

```sh
QT_QPA_PLATFORM=offscreen \
ZELYRACHESS_SCREENSHOT_PATH="$PWD/docs/screenshots/zelyrachess-position-editor.png" \
build/zelyra-release/board_tests capturePositionEditorScreenshot
```

Recreate the Learning Center capture:

```sh
QT_QPA_PLATFORM=offscreen \
ZELYRACHESS_SCREENSHOT_PATH="$PWD/docs/screenshots/zelyrachess-learning-center.png" \
build/zelyra-release/board_tests captureLearningCenterScreenshot
```
