#include "imagetransform.h"

#include <QCheckBox>
#include <QDial>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTransform>
#include <QVBoxLayout>

ImageTransform::ImageTransform(QWidget *parent)
    : QWidget(parent, Qt::Window) // 有 parent 但仍是獨立視窗，主視窗關閉時一併釋放
{
    setWindowTitle("ImageTransform");
    resize(700, 450);

    // ---------- 左側：鏡射群組 ----------
    mirrorGroup = new QGroupBox("鏡射", this);
    hCheckBox = new QCheckBox("水平", mirrorGroup);
    vCheckBox = new QCheckBox("垂直", mirrorGroup);
    mirrorButton = new QPushButton("執行", mirrorGroup);

    QVBoxLayout *groupLayout = new QVBoxLayout(mirrorGroup);
    groupLayout->addWidget(hCheckBox);
    groupLayout->addWidget(vCheckBox);
    groupLayout->addWidget(mirrorButton);

    // ---------- 左側：存檔與旋轉旋鈕 ----------
    saveButton = new QPushButton("存檔", this);

    rotateDial = new QDial(this);
    rotateDial->setRange(0, 359);
    rotateDial->setWrapping(true);
    rotateDial->setNotchesVisible(true);
    rotateDial->setNotchTarget(15);
    rotateDial->setFixedSize(120, 120);

    angleLabel = new QLabel("旋轉：0°", this);
    angleLabel->setAlignment(Qt::AlignCenter);

    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addWidget(mirrorGroup);
    leftLayout->addWidget(saveButton);
    leftLayout->addWidget(rotateDial, 0, Qt::AlignHCenter);
    leftLayout->addWidget(angleLabel);
    leftLayout->addStretch();

    // ---------- 右側：預覽 ----------
    inWin = new QLabel(this);
    inWin->setAlignment(Qt::AlignCenter);
    inWin->setMinimumSize(300, 200);
    inWin->setStyleSheet("background-color: white;");

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addLayout(leftLayout);
    mainLayout->addWidget(inWin, 1);

    // ---------- typed connect ----------
    connect(mirrorButton, &QPushButton::clicked, this, &ImageTransform::mirroredImage);
    connect(rotateDial, &QDial::valueChanged, this, &ImageTransform::rotatedImage);
    connect(saveButton, &QPushButton::clicked, this, &ImageTransform::saveImage);
}

ImageTransform::~ImageTransform()
{
}

void ImageTransform::setImage(const QImage &image)
{
    srcImg = image; // 複本（QImage 隱式共用，修改時才複製），不影響主視窗原圖
    dstImg = image;

    // 重開視窗時不殘留上次的狀態
    QSignalBlocker blocker(rotateDial);
    rotateDial->setValue(0);
    angleLabel->setText("旋轉：0°");
    hCheckBox->setChecked(false);
    vCheckBox->setChecked(false);

    updatePreview();
}

QImage ImageTransform::mirror(const QImage &image, bool horizontal, bool vertical)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    Qt::Orientations o;
    if (horizontal)
        o |= Qt::Horizontal;
    if (vertical)
        o |= Qt::Vertical;
    return o ? image.flipped(o) : image;
#else
    return image.mirrored(horizontal, vertical);
#endif
}

QImage ImageTransform::rotate(const QImage &image, int angle)
{
    QTransform t;
    t.rotate(angle);
    return image.transformed(t, Qt::SmoothTransformation);
}

// 鏡射：作用在目前看到的結果上（累積），並把它設為新的旋轉基準、旋鈕歸零
void ImageTransform::mirroredImage()
{
    if (dstImg.isNull())
        return;

    const bool h = hCheckBox->isChecked();
    const bool v = vCheckBox->isChecked();
    if (!h && !v)
        return;

    dstImg = mirror(dstImg, h, v);
    srcImg = dstImg;

    QSignalBlocker blocker(rotateDial);
    rotateDial->setValue(0);
    angleLabel->setText("旋轉：0°");

    updatePreview();
}

// 旋轉：旋鈕值是「相對基準 srcImg 的絕對角度」
// 所以 0→30→90 的結果是 90°，不會累加成 120°
void ImageTransform::rotatedImage()
{
    if (srcImg.isNull())
        return;

    const int angle = rotateDial->value();
    dstImg = rotate(srcImg, angle);
    angleLabel->setText(QString("旋轉：%1°").arg(angle));
    updatePreview();
}

void ImageTransform::saveImage()
{
    if (dstImg.isNull())
    {
        QMessageBox::information(this, "存檔", "目前沒有影像可以儲存。");
        return;
    }

    QString path = QFileDialog::getSaveFileName(
        this,
        "檔名",
        "transformed.png",
        "PNG (*.png);;JPEG (*.jpg *.jpeg);;BMP (*.bmp)");

    if (path.isEmpty())
        return; // 取消：不存檔、畫面不變

    if (!dstImg.save(path))
    {
        QMessageBox::warning(this, "存檔失敗", QString("無法寫入：\n%1").arg(path));
        return;
    }

    QMessageBox::information(this, "存檔", QString("已儲存：\n%1").arg(path));
}

void ImageTransform::updatePreview()
{
    if (dstImg.isNull())
    {
        inWin->clear();
        return;
    }

    // 只縮放顯示用的 QPixmap，dstImg 像素不變；
    // 小圖放大用 FastTransformation，像素格子清楚（方便 3×2 測試圖檢查）
    QPixmap pix = QPixmap::fromImage(dstImg);
    const QSize area = inWin->size();
    const bool enlarge = pix.width() < area.width() && pix.height() < area.height();
    pix = pix.scaled(area, Qt::KeepAspectRatio,
                     enlarge ? Qt::FastTransformation : Qt::SmoothTransformation);
    inWin->setPixmap(pix);
}

void ImageTransform::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updatePreview();
}
