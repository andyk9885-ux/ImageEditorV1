#include "mainwindow.h"
#include "imagetransform.h"
#include "imagethreshold.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QTransform>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QScrollArea>
#include <QStatusBar>
#include <QStyle>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("影像編輯器 V1"));
    resize(1000, 700);

    // centralWidget: image workspace
    m_imageLabel = new QLabel(tr("請從「檔案」>「開啟」(Ctrl+O) 載入影像"));
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setBackgroundRole(QPalette::Base);
    m_imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_imageLabel->setScaledContents(false);

    m_scroll = new QScrollArea;
    m_scroll->setBackgroundRole(QPalette::Dark);
    m_scroll->setAlignment(Qt::AlignCenter);
    m_scroll->setWidget(m_imageLabel);
    m_scroll->setWidgetResizable(true);
    setCentralWidget(m_scroll);

    createActions();
    createMenus();
    createToolBar();
    createStatusBar();
    updateActions();
}

void MainWindow::createActions()
{
    QStyle *st = style();

    m_openAct = new QAction(st->standardIcon(QStyle::SP_DialogOpenButton), tr("開啟(&O)..."), this);
    m_openAct->setShortcut(QKeySequence::Open);
    m_openAct->setStatusTip(tr("開啟影像檔"));
    connect(m_openAct, &QAction::triggered, this, &MainWindow::openImage);

    m_saveAct = new QAction(st->standardIcon(QStyle::SP_DialogSaveButton), tr("另存新檔(&S)..."), this);
    m_saveAct->setShortcut(QKeySequence::Save);
    m_saveAct->setStatusTip(tr("將影像儲存成檔案"));
    connect(m_saveAct, &QAction::triggered, this, &MainWindow::saveImage);

    m_exitAct = new QAction(st->standardIcon(QStyle::SP_DialogCloseButton), tr("結束(&X)"), this);
    m_exitAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q));
    m_exitAct->setStatusTip(tr("結束程式"));
    connect(m_exitAct, &QAction::triggered, this, &QWidget::close);

    m_undoAct = new QAction(st->standardIcon(QStyle::SP_ArrowBack), tr("復原(&U)"), this);
    m_undoAct->setShortcut(QKeySequence::Undo);
    m_undoAct->setStatusTip(tr("復原上一個編輯動作"));
    connect(m_undoAct, &QAction::triggered, this, &MainWindow::undo);

    m_rotateAct = new QAction(st->standardIcon(QStyle::SP_BrowserReload), tr("向右旋轉 90°(&R)"), this);
    m_rotateAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_R));
    connect(m_rotateAct, &QAction::triggered, this, &MainWindow::rotateRight);

    m_flipAct = new QAction(st->standardIcon(QStyle::SP_ArrowRight), tr("水平翻轉(&F)"), this);
    m_flipAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
    connect(m_flipAct, &QAction::triggered, this, &MainWindow::flipHorizontal);

    m_grayAct = new QAction(st->standardIcon(QStyle::SP_DriveHDIcon), tr("灰階(&G)"), this);
    m_grayAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
    connect(m_grayAct, &QAction::triggered, this, &MainWindow::grayscale);

    m_invertAct = new QAction(st->standardIcon(QStyle::SP_DialogResetButton), tr("反相(&I)"), this);
    m_invertAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_I));
    connect(m_invertAct, &QAction::triggered, this, &MainWindow::invertColors);

    m_zoomInAct = new QAction(tr("放大(&I)"), this);
    m_zoomInAct->setShortcut(QKeySequence::ZoomIn);
    connect(m_zoomInAct, &QAction::triggered, this, &MainWindow::zoomIn);

    m_zoomOutAct = new QAction(tr("縮小(&O)"), this);
    m_zoomOutAct->setShortcut(QKeySequence::ZoomOut);
    connect(m_zoomOutAct, &QAction::triggered, this, &MainWindow::zoomOut);

    m_fitAct = new QAction(tr("符合視窗大小(&F)"), this);
    m_fitAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    m_fitAct->setCheckable(true);
    m_fitAct->setChecked(true);
    connect(m_fitAct, &QAction::triggered, this, &MainWindow::fitToWindow);

    m_aboutAct = new QAction(tr("關於(&A)"), this);
    connect(m_aboutAct, &QAction::triggered, this, &MainWindow::about);

    // V2：幾何轉換
    m_geometryAct = new QAction(st->standardIcon(QStyle::SP_FileDialogDetailedView), tr("幾何轉換(&T)..."), this);
    m_geometryAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    m_geometryAct->setStatusTip(tr("開啟幾何轉換視窗：鏡射、旋轉、另存"));
    connect(m_geometryAct, &QAction::triggered, this, &MainWindow::showGeometryTransform);

    // V3：直方圖
    m_histAct = new QAction(st->standardIcon(QStyle::SP_FileDialogListView), tr("直方圖(&H)..."), this);
    m_histAct->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_H));
    m_histAct->setStatusTip(tr("統計原始影像的 256 灰階次數並畫成長條圖"));
    connect(m_histAct, &QAction::triggered, this, &MainWindow::showHistogram);

    // V3：二值化
    m_binaryAct = new QAction(st->standardIcon(QStyle::SP_DialogApplyButton), tr("二值化(&B)"), this);
    m_binaryAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_B));
    m_binaryAct->setStatusTip(tr("用自動閥值把影像轉成黑白二值影像"));
    connect(m_binaryAct, &QAction::triggered, this, &MainWindow::binarizeImage);

    // V3：二元閥值化視窗（挑戰）
    m_thresholdAct = new QAction(st->standardIcon(QStyle::SP_FileDialogContentsView), tr("二元閥值化(&E)..."), this);
    m_thresholdAct->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_B));
    m_thresholdAct->setStatusTip(tr("開啟二元閥值化視窗：拉桿調閥值、即時預覽、另存"));
    connect(m_thresholdAct, &QAction::triggered, this, &MainWindow::showThresholdWindow);
}

void MainWindow::createMenus()
{
    QMenu *file = menuBar()->addMenu(tr("檔案(&F)"));
    file->addAction(m_openAct);
    file->addAction(m_saveAct);
    file->addSeparator();
    file->addAction(m_exitAct);

    QMenu *edit = menuBar()->addMenu(tr("編輯(&E)"));
    edit->addAction(m_undoAct);

    QMenu *image = menuBar()->addMenu(tr("影像(&I)"));
    image->addAction(m_rotateAct);
    image->addAction(m_flipAct);
    image->addAction(m_grayAct);
    image->addAction(m_invertAct);
    image->addSeparator();
    image->addAction(m_geometryAct);
    image->addSeparator();
    image->addAction(m_histAct);        // V3
    image->addAction(m_binaryAct);      // V3
    image->addAction(m_thresholdAct);   // V3

    QMenu *view = menuBar()->addMenu(tr("檢視(&V)"));
    view->addAction(m_zoomInAct);
    view->addAction(m_zoomOutAct);
    view->addAction(m_fitAct);

    QMenu *help = menuBar()->addMenu(tr("說明(&H)"));
    help->addAction(m_aboutAct);
}

void MainWindow::createToolBar()
{
    QToolBar *tb = addToolBar(tr("主工具列"));
    tb->setMovable(false);
    tb->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);   // 圖示旁顯示文字，「復原」才找得到
    tb->addAction(m_openAct);
    tb->addAction(m_saveAct);
    tb->addSeparator();
    tb->addAction(m_undoAct);
    tb->addSeparator();
    tb->addAction(m_rotateAct);
    tb->addAction(m_flipAct);
    tb->addAction(m_grayAct);
    tb->addAction(m_invertAct);
    tb->addSeparator();
    tb->addAction(m_geometryAct);
    tb->addSeparator();
    tb->addAction(m_histAct);        // V3
    tb->addAction(m_binaryAct);      // V3
    tb->addAction(m_thresholdAct);   // V3
    tb->addSeparator();
    tb->addAction(m_exitAct);
}

void MainWindow::createStatusBar()
{
    m_statusInfo = new QLabel(tr("尚未載入影像"));
    statusBar()->addPermanentWidget(m_statusInfo);
    statusBar()->showMessage(tr("就緒"));
}

// ---------- slots ----------

void MainWindow::openImage()
{
    if (!maybeSave())
        return;
    const QString path = QFileDialog::getOpenFileName(
        this, tr("開啟影像"), QString(),
        tr("影像檔 (*.png *.jpg *.jpeg *.bmp *.gif);;所有檔案 (*)"));
    if (path.isEmpty())
        return;

    loadImage(path);
}

bool MainWindow::loadImage(const QString &path)
{
    QImage img(path);
    if (img.isNull()) {
        QMessageBox::warning(this, tr("開啟影像"), tr("無法載入 %1").arg(path));
        return false;
    }
    m_image = img.convertToFormat(QImage::Format_ARGB32);
    m_undoStack.clear();
    m_filePath = path;
    m_modified = false;
    m_fit = true;
    m_fitAct->setChecked(true);
    m_scale = 1.0;
    setWindowTitle(tr("%1 - 影像編輯器 V1").arg(QFileInfo(path).fileName()));
    statusBar()->showMessage(tr("已載入 %1").arg(path), 3000);
    refreshView();
    updateActions();
    refreshHistogramWindow();   // V3
    return true;
}

void MainWindow::saveImage()
{
    if (m_image.isNull())
        return;
    const QString path = QFileDialog::getSaveFileName(
        this, tr("儲存影像"), m_filePath,
        tr("PNG (*.png);;JPEG (*.jpg *.jpeg);;BMP (*.bmp)"));
    if (path.isEmpty())
        return;
    if (!m_image.save(path)) {
        QMessageBox::warning(this, tr("儲存影像"), tr("無法儲存 %1").arg(path));
        return;
    }
    m_modified = false;
    statusBar()->showMessage(tr("已儲存 %1").arg(path), 3000);
}

void MainWindow::undo()
{
    if (m_undoStack.isEmpty())
        return;
    m_image = m_undoStack.pop();
    m_modified = !m_undoStack.isEmpty();
    refreshView();
    updateActions();
    refreshHistogramWindow();   // V3
}

void MainWindow::rotateRight()
{
    applyEdit(m_image.transformed(QTransform().rotate(90)));
}

void MainWindow::flipHorizontal()
{
    applyEdit(m_image.flipped(Qt::Horizontal));
}

void MainWindow::grayscale()
{
    QImage g = m_image.convertToFormat(QImage::Format_Grayscale8)
                   .convertToFormat(QImage::Format_ARGB32);
    applyEdit(g);
}

void MainWindow::invertColors()
{
    QImage i = m_image;
    i.invertPixels(QImage::InvertRgb);
    applyEdit(i);
}

void MainWindow::zoomIn()
{
    m_fit = false;
    m_fitAct->setChecked(false);
    m_scale = qMin(m_scale * 1.25, 8.0);
    refreshView();
}

void MainWindow::zoomOut()
{
    m_fit = false;
    m_fitAct->setChecked(false);
    m_scale = qMax(m_scale / 1.25, 0.05);
    refreshView();
}

void MainWindow::fitToWindow()
{
    m_fit = m_fitAct->isChecked();
    if (!m_fit)
        m_scale = 1.0;
    refreshView();
}

void MainWindow::about()
{
    QMessageBox::about(this, tr("關於"),
                       tr("影像編輯器 V1\n以 QMainWindow 與共用 QAction 建立的主視窗骨架。"));
}

// V2：幾何轉換入口——檢查有圖 → setImage(目前影像) → show，視窗只建立一次
void MainWindow::showGeometryTransform()
{
    if (m_image.isNull()) {
        QMessageBox::information(this, tr("幾何轉換"), tr("請先開啟一張影像。"));
        return;
    }
    if (!m_transformWin)
        m_transformWin = new ImageTransform(this);

    m_transformWin->setImage(m_image);   // 每次交接目前影像，避免顯示舊圖；主視窗影像不會被改
    m_transformWin->show();
    m_transformWin->raise();
    m_transformWin->activateWindow();
}

// ---------- V3：直方圖 ----------

// 入口：統計 → 繪圖 → 顯示在可重用的直方圖視窗
void MainWindow::showHistogram()
{
    if (m_image.isNull()) {
        QMessageBox::information(this, tr("直方圖"), tr("請先開啟一張影像。"));
        return;
    }
    if (!m_histWin) {
        m_histWin = new QLabel(this, Qt::Window);   // 有 parent 但仍是獨立視窗
        m_histWin->setWindowTitle(tr("直方圖"));
        m_histWin->setAlignment(Qt::AlignCenter);
        m_histWin->setStyleSheet("background-color: white;");
    }
    calcHist(m_image);
    m_histWin->setPixmap(QPixmap::fromImage(drawHistogram()));
    m_histWin->adjustSize();
    m_histWin->show();
    m_histWin->raise();
    m_histWin->activateWindow();
}

// V3：二值化——用自動閥值處理目前影像，結果走 applyEdit() 所以可以復原
void MainWindow::binarizeImage()
{
    if (m_image.isNull())
        return;

    const int t = computeThreshold();
    applyEdit(makeBinary(m_image, t).convertToFormat(QImage::Format_ARGB32));
    statusBar()->showMessage(tr("已二值化（自動閥值 T = %1）").arg(t), 3000);
}

// V3 挑戰：二元閥值化視窗入口，作法比照 showGeometryTransform()
void MainWindow::showThresholdWindow()
{
    if (m_image.isNull()) {
        QMessageBox::information(this, tr("二元閥值化"), tr("請先開啟一張影像。"));
        return;
    }
    if (!m_thresholdWin)
        m_thresholdWin = new ImageThreshold(this);

    m_thresholdWin->setImage(m_image);   // 每次交接目前影像；主視窗影像不會被改
    m_thresholdWin->show();
    m_thresholdWin->raise();
    m_thresholdWin->activateWindow();
}


// ---------- helpers ----------

void MainWindow::applyEdit(const QImage &newImage)
{
    if (m_image.isNull())
        return;
    m_undoStack.push(m_image);
    m_image = newImage;
    m_modified = true;
    refreshView();
    updateActions();
    refreshHistogramWindow();   // V3
}

void MainWindow::refreshView()
{
    if (m_image.isNull()) {
        m_imageLabel->setPixmap(QPixmap());
        m_imageLabel->setText(tr("請從「檔案」>「開啟」(Ctrl+O) 載入影像"));
        m_statusInfo->setText(tr("尚未載入影像"));
        return;
    }
    QPixmap pm = QPixmap::fromImage(m_image);
    if (m_fit) {
        pm = pm.scaled(m_scroll->viewport()->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
        m_imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    } else {
        pm = pm.scaled(m_image.size() * m_scale, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    m_imageLabel->setPixmap(pm);
    m_imageLabel->resize(m_fit ? m_scroll->viewport()->size() : pm.size());
    m_scroll->setWidgetResizable(m_fit);
    m_statusInfo->setText(tr("%1 × %2 像素 | %3%")
                              .arg(m_image.width()).arg(m_image.height())
                              .arg(m_fit ? tr("符合視窗") : QString::number(int(m_scale * 100))));
}

void MainWindow::updateActions()
{
    const bool has = !m_image.isNull();
    m_saveAct->setEnabled(has);
    m_rotateAct->setEnabled(has);
    m_flipAct->setEnabled(has);
    m_grayAct->setEnabled(has);
    m_invertAct->setEnabled(has);
    m_zoomInAct->setEnabled(has);
    m_zoomOutAct->setEnabled(has);
    m_fitAct->setEnabled(has);
    m_geometryAct->setEnabled(has);
    m_histAct->setEnabled(has);        // V3
    m_binaryAct->setEnabled(has);      // V3
    m_thresholdAct->setEnabled(has);   // V3
    m_undoAct->setEnabled(!m_undoStack.isEmpty());
}

bool MainWindow::maybeSave()
{
    if (!m_modified)
        return true;
    QMessageBox box(QMessageBox::Warning, tr("尚未儲存的變更"),
                    tr("影像已被修改。\n是否儲存變更？"),
                    QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, this);
    box.setButtonText(QMessageBox::Save, tr("儲存"));
    box.setButtonText(QMessageBox::Discard, tr("不儲存"));
    box.setButtonText(QMessageBox::Cancel, tr("取消"));
    const int r = box.exec();
    if (r == QMessageBox::Save) {
        saveImage();
        return !m_modified;
    }
    return r == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}

// ---------- V3 helpers ----------

// 統計來源一律是原始影像 m_image，不是 refreshView() 裡縮放後的 QPixmap，
// 所以放大／縮小畫面時直方圖不會改變。
void MainWindow::calcHist(const QImage &image)
{
    ImageThreshold::histogram(image, m_hist);
}

// 用 QPainter 把 m_hist 畫成長條圖，回傳一張可直接顯示的 QImage
QImage MainWindow::drawHistogram() const
{
    const int barW = 2;                    // 每個灰階畫 2 px 寬
    const int left = 48, top = 44;
    const int plotW = 256 * barW;          // 512
    const int plotH = 220;
    const int imgW = left + plotW + 16;
    const int imgH = top + plotH + 40;

    QImage canvas(imgW, imgH, QImage::Format_ARGB32);
    canvas.fill(Qt::white);

    QPainter p(&canvas);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    int maxCount = 0;
    long long total = 0;
    for (int i = 0; i < 256; ++i) {
        maxCount = qMax(maxCount, m_hist[i]);
        total += m_hist[i];
    }

    // 標題：總像素數可直接對照 寬 x 高，是最快的驗錯判準
    p.setPen(Qt::black);
    p.drawText(QRect(0, 6, imgW, 18), Qt::AlignCenter,
               tr("直方圖　總像素 = %1 × %2 = %3")
                   .arg(m_image.width()).arg(m_image.height()).arg(total));
    p.drawText(QRect(0, 24, imgW, 18), Qt::AlignCenter,
               tr("最高次數 = %1　自動閥值 T = %2").arg(maxCount).arg(computeThreshold()));

    // 座標軸
    p.setPen(QPen(Qt::darkGray, 1));
    p.drawLine(left - 1, top, left - 1, top + plotH);
    p.drawLine(left - 1, top + plotH, left + plotW, top + plotH);

    // 長條
    if (maxCount > 0) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(60, 80, 160));
        for (int i = 0; i < 256; ++i) {
            if (m_hist[i] == 0)
                continue;
            const int h = qMax(1, int(qRound(double(m_hist[i]) / maxCount * plotH)));
            p.drawRect(left + i * barW, top + plotH - h, barW, h);
        }
    }

    // 閥值位置（紅色虛線）
    const int t = computeThreshold();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Qt::red, 1, Qt::DashLine));
    p.drawLine(left + t * barW, top, left + t * barW, top + plotH);

    // 刻度文字
    p.setPen(Qt::black);
    const int ticks[] = {0, 64, 128, 192, 255};
    for (int v : ticks)
        p.drawText(QRect(left + v * barW - 20, top + plotH + 4, 40, 16),
                   Qt::AlignCenter, QString::number(v));
    p.drawText(QRect(0, top - 2, left - 4, 16), Qt::AlignRight | Qt::AlignVCenter,
               QString::number(maxCount));
    p.drawText(QRect(0, top + plotH - 14, left - 4, 16), Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("0"));
    p.drawText(QRect(0, imgH - 20, imgW, 16), Qt::AlignCenter, tr("灰階值 (0–255)"));

    p.end();
    return canvas;
}

// 由直方圖求閥值；實際演算法放在 ImageThreshold，主視窗與閥值化視窗共用同一份
int MainWindow::computeThreshold() const
{
    if (m_image.isNull())
        return 128;
    int hist[256];
    ImageThreshold::histogram(m_image, hist);
    return ImageThreshold::otsuThreshold(hist, m_image.width() * m_image.height());
}

QImage MainWindow::makeBinary(const QImage &image, int threshold) const
{
    return ImageThreshold::binarize(image, threshold);
}

// 原圖內容變了（編輯／復原／重新開檔）才重畫；單純縮放畫面不會呼叫到這裡
void MainWindow::refreshHistogramWindow()
{
    if (!m_histWin || !m_histWin->isVisible() || m_image.isNull())
        return;
    calcHist(m_image);
    m_histWin->setPixmap(QPixmap::fromImage(drawHistogram()));
    m_histWin->adjustSize();
}
