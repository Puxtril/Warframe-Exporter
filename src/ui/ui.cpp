#include "ui/ui.h"

int main(int argc, char** argv)
{
    // I encountered this bug when packaging as an appimage.
    // QT dynamically attempts to load GStreamer instead of ffmpeg.
    // It was more difficult to replace this in the appimage itself,
    //   and this program only supports ffmpeg, anyway.
    char forceFfmpegEnv[] = "QT_MEDIA_BACKEND=ffmpeg";
    #if defined WIN32 || defined MINGW
        // WHY????????????????????????????????????????????
	    _putenv(forceFfmpegEnv);
    #else
        putenv(forceFfmpegEnv);
    #endif

    QSurfaceFormat defaultFormat;
    defaultFormat.setMajorVersion(4);
    defaultFormat.setMinorVersion(5);
    defaultFormat.setProfile(QSurfaceFormat::CompatibilityProfile);
    defaultFormat.setRenderableType(QSurfaceFormat::OpenGL);
    defaultFormat.setDepthBufferSize(24);
    defaultFormat.setOption(QSurfaceFormat::DeprecatedFunctions);
    QSurfaceFormat::setDefaultFormat(defaultFormat);

    QApplication app(argc, argv);
    
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette palette = app.palette();
    palette.setColor(QPalette::Highlight, QColor(99, 114, 250));
    app.setPalette(palette);
	
	QIcon appIcon(":/AppIcon.png");
    
    UiMainWindow mainWindow;
	mainWindow.setWindowIcon(appIcon);
    UiExporter window;
    window.setup(&mainWindow);
    mainWindow.loadGeometry();
    
    QDialog dialog;
	dialog.setWindowIcon(appIcon);
    UiPicker picker;
    picker.setupUi(&dialog);
    picker.connect(&dialog, &mainWindow, &window);
    picker.loadSettings();
    dialog.show();
    
    return app.exec();
}