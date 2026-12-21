#pragma once

#include <QMainWindow>
#include <QImage>
#include <QStack>

class QAction;
class QLabel;
class QScrollArea;
class ImageTransform;
class ImageThreshold;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    // 從路徑載入影像（openImage() 與命令列參數共用，也方便自動化測試取畫面）
    bool loadImage(const QString &path);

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
    void showGeometryTransform();   // V2：開啟幾何轉換視窗
    void showHistogram();           // V3：計算並顯示直方圖
    void binarizeImage();           // V3：以自動閥值把目前影像二值化
    void showThresholdWindow();     // V3：開啟二元閥值化視窗（挑戰）

private:
    void createActions();
    void createMenus();
    void createToolBar();
    void createStatusBar();

    void applyEdit(const QImage &newImage);   // push undo stack + refresh
    void calcHist(const QImage &image);       // V3：統計 256 灰階次數，結果存進 m_hist
    QImage drawHistogram() const;             // V3：用 QPainter 把 m_hist 畫成長條圖
    int computeThreshold() const;             // V3：由直方圖求二值化閥值
    QImage makeBinary(const QImage &image, int threshold) const;  // V3：產生二值影像
    void refreshHistogramWindow();            // V3：直方圖視窗開著時跟著原圖更新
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

    // V3：直方圖矩陣（256 個灰階各出現幾次），統計來源一律是 m_image
    int m_hist[256] = {0};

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
    QAction *m_geometryAct = nullptr;   // V2：幾何轉換（選單與工具列共用）
    QAction *m_histAct = nullptr;       // V3：直方圖
    QAction *m_binaryAct = nullptr;     // V3：二值化
    QAction *m_thresholdAct = nullptr;  // V3：二元閥值化視窗

    // V2：可重用的幾何轉換視窗（第一次使用時建立）
    ImageTransform *m_transformWin = nullptr;

    // V3：可重用的直方圖顯示視窗與二元閥值化視窗（第一次使用時建立）
    QLabel *m_histWin = nullptr;
    ImageThreshold *m_thresholdWin = nullptr;
};
