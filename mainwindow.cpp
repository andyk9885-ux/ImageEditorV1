#include "mainwindow.h"
#include "imagetransform.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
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

    QImage img(path);
    if (img.isNull()) {
        QMessageBox::warning(this, tr("開啟影像"), tr("無法載入 %1").arg(path));
        return;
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
