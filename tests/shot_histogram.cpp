// W03 測試佐證（畫面）：用 -platform offscreen 跑真正的 MainWindow / ImageTransform，
// 依 T0~T4 操作後用 QWidget::grab() 存成 PNG，不會干擾桌面。
//
//   shot_histogram.exe <testdata 目錄> <輸出目錄>

#include "mainwindow.h"
#include "imagetransform.h"

#include <QApplication>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QtGui/QImage>
#include <cstdio>

static QWidget *topLevelByTitle(const QString &title)
{
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget *w : widgets)
        if (w->isVisible() && w->windowTitle() == title)
            return w;
    return nullptr;
}

static void shot(QWidget *w, const QString &file)
{
    if (!w) { printf("  !! 找不到視窗: %s\n", qPrintable(file)); return; }
    QApplication::processEvents();
    printf("  %s : %s\n", w->grab().save(file) ? "OK " : "FAIL", qPrintable(file));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    const QString data = argc > 1 ? QString::fromLocal8Bit(argv[1]) : "testdata";
    const QString out  = argc > 2 ? QString::fromLocal8Bit(argv[2]) : ".";

    MainWindow w;
    w.resize(1320, 740);
    w.show();
    QApplication::processEvents();

    // ---- T0：未開圖，直方圖動作應為停用 ----
    printf("T0 未開圖\n");
    shot(&w, out + "/T0_未開圖_動作停用.png");
    printf("  直方圖視窗存在？ %s\n", topLevelByTitle("直方圖") ? "是(不符預期)" : "否(符合預期)");

    // ---- T1：開 A → 直方圖 ----
    printf("T1 開 A -> 直方圖\n");
    w.loadImage(data + "/A_3x2.png");
    QMetaObject::invokeMethod(&w, "showHistogram");
    QApplication::processEvents();
    shot(topLevelByTitle("直方圖"), out + "/T1_測試圖A_直方圖.png");
    shot(&w, out + "/T1_測試圖A_主視窗.png");

    // ---- T2：換成全黑的 B，連按兩次 ----
    printf("T2 A -> B，直方圖按兩次\n");
    w.loadImage(data + "/B_2x2_black.png");
    QMetaObject::invokeMethod(&w, "showHistogram");
    QApplication::processEvents();
    QMetaObject::invokeMethod(&w, "showHistogram");
    QApplication::processEvents();
    shot(topLevelByTitle("直方圖"), out + "/T2_測試圖B_直方圖_按兩次.png");

    // ---- T3：開 A，只放大顯示，再看直方圖 ----
    printf("T3 開 A，放大顯示後再看直方圖\n");
    w.loadImage(data + "/A_3x2.png");
    QMetaObject::invokeMethod(&w, "showHistogram");
    QApplication::processEvents();
    for (int i = 0; i < 4; ++i)
        QMetaObject::invokeMethod(&w, "zoomIn");
    QApplication::processEvents();
    shot(&w, out + "/T3_放大顯示_主視窗.png");
    shot(topLevelByTitle("直方圖"), out + "/T3_放大後_直方圖不變.png");

    // ---- T4：幾何轉換視窗水平翻轉，主視窗來源不變 ----
    printf("T4 幾何轉換水平翻轉\n");
    w.loadImage(data + "/A_3x2.png");
    QMetaObject::invokeMethod(&w, "showHistogram");
    QMetaObject::invokeMethod(&w, "showGeometryTransform");
    QApplication::processEvents();
    if (QWidget *tw = topLevelByTitle("ImageTransform")) {
        const auto boxes = tw->findChildren<QCheckBox *>();
        for (QCheckBox *b : boxes)
            if (b->text() == "水平") b->setChecked(true);
        const auto btns = tw->findChildren<QPushButton *>();
        for (QPushButton *b : btns)
            if (b->text() == "執行") b->click();
        QApplication::processEvents();
        shot(tw, out + "/T4_幾何轉換_水平翻轉預覽.png");
    } else {
        printf("  !! 找不到 ImageTransform 視窗\n");
    }
    shot(topLevelByTitle("直方圖"), out + "/T4_主視窗來源直方圖不變.png");

    // ---- 延伸挑戰：二元閥值化視窗 ----
    printf("延伸挑戰 二元閥值化視窗\n");
    QMetaObject::invokeMethod(&w, "showThresholdWindow");
    QApplication::processEvents();
    shot(topLevelByTitle("ImageThreshold"), out + "/延伸_二元閥值化視窗.png");

    return 0;
}
