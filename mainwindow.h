#pragma once

#include <QMainWindow>
#include <QImage>
#include <QStack>

class QAction;
class QLabel;
class QScrollArea;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void openImage();
    void saveImage();
    void undo();
    void rotateRight();
    void flipHorizontal();
    void grayscale();
    void invertColors();
    void zoomIn();
    void zoomOut();
    void fitToWindow();
    void about();

private:
    void createActions();
    void createMenus();
    void createToolBar();
    void createStatusBar();

    void applyEdit(const QImage &newImage);   // push undo stack + refresh
    void refreshView();
    void updateActions();
    bool maybeSave();

    // central widget
    QScrollArea *m_scroll = nullptr;
    QLabel *m_imageLabel = nullptr;
    QLabel *m_statusInfo = nullptr;

    // data
    QImage m_image;
    QStack<QImage> m_undoStack;
    QString m_filePath;
    bool m_modified = false;
    double m_scale = 1.0;
    bool m_fit = true;

    // shared QActions (used by both Menu and ToolBar)
    QAction *m_openAct = nullptr;
    QAction *m_saveAct = nullptr;
    QAction *m_exitAct = nullptr;
    QAction *m_undoAct = nullptr;
    QAction *m_rotateAct = nullptr;
    QAction *m_flipAct = nullptr;
    QAction *m_grayAct = nullptr;
    QAction *m_invertAct = nullptr;
    QAction *m_zoomInAct = nullptr;
    QAction *m_zoomOutAct = nullptr;
    QAction *m_fitAct = nullptr;
    QAction *m_aboutAct = nullptr;
};
