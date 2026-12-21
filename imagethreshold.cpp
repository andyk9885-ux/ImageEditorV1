#include "imagethreshold.h"

#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>

#include <algorithm>

ImageThreshold::ImageThreshold(QWidget *parent)
    : QWidget(parent, Qt::Window) // 有 parent 但仍是獨立視窗，主視窗關閉時一併釋放
{
    setWindowTitle("ImageThreshold");
    resize(700, 450);

    // ---------- 左側：閥值控制 ----------
    thresholdLabel = new QLabel("閥值：128", this);
    thresholdLabel->setAlignment(Qt::AlignCenter);

    thresholdSlider = new QSlider(Qt::Horizontal, this);
    thresholdSlider->setRange(0, 255);
    thresholdSlider->setValue(128);
    thresholdSlider->setTickPosition(QSlider::TicksBelow);
    thresholdSlider->setTickInterval(32);

    autoButton = new QPushButton("自動閥值 (Otsu)", this);
    saveButton = new QPushButton("存檔", this);

    infoLabel = new QLabel("尚未載入影像", this);
    infoLabel->setWordWrap(true);

    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addWidget(thresholdLabel);
    leftLayout->addWidget(thresholdSlider);
    leftLayout->addWidget(autoButton);
    leftLayout->addWidget(saveButton);
    leftLayout->addWidget(infoLabel);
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
    connect(thresholdSlider, &QSlider::valueChanged, this, &ImageThreshold::thresholdChanged);
    connect(autoButton, &QPushButton::clicked, this, &ImageThreshold::autoThreshold);
    connect(saveButton, &QPushButton::clicked, this, &ImageThreshold::saveImage);
}

ImageThreshold::~ImageThreshold()
{
}

void ImageThreshold::setImage(const QImage &image)
{
    srcImg = image; // 複本（QImage 隱式共用，修改時才複製），不影響主視窗原圖
    autoThreshold(); // 一進來先給一個合理的起始閥值，並更新預覽
}

// ---------- 純影像運算 ----------

void ImageThreshold::histogram(const QImage &image, int hist[256])
{
    std::fill(hist, hist + 256, 0);
    if (image.isNull())
        return;

    // 固定轉成 ARGB32 後用 qGray() 取灰階，彩色圖與灰階圖都適用；
    // 純灰階像素（R=G=B）經 qGray() 會原值回來，方便用 3x2 測試圖驗證。
    const QImage src = image.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < src.height(); ++y)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        for (int x = 0; x < src.width(); ++x)
            ++hist[qGray(line[x])];
    }
}

int ImageThreshold::otsuThreshold(const int hist[256], int totalPixels)
{
    if (totalPixels <= 0)
        return 128;

    double sumAll = 0.0;
    for (int i = 0; i < 256; ++i)
        sumAll += double(i) * hist[i];

    double sumB = 0.0;   // 背景（<= t）的灰階總和
    int wB = 0;          // 背景像素數
    double maxVar = -1.0;
    int best = 0;

    for (int t = 0; t < 256; ++t)
    {
        wB += hist[t];
        if (wB == 0)
            continue;
        const int wF = totalPixels - wB; // 前景像素數
        if (wF == 0)
            break;

        sumB += double(t) * hist[t];
        const double mB = sumB / wB;                 // 背景平均灰階
        const double mF = (sumAll - sumB) / wF;      // 前景平均灰階
        const double var = double(wB) * wF * (mB - mF) * (mB - mF); // 類間變異數
        if (var > maxVar)
        {
            maxVar = var;
            best = t;
        }
    }
    // best 是「背景的最後一個灰階」(g <= best)，而 binarize() 用的是 g >= T，
    // 所以回傳 best + 1，兩邊的分界才會落在同一條線上。
    return qMin(best + 1, 255);
}

QImage ImageThreshold::binarize(const QImage &image, int threshold)
{
    if (image.isNull())
        return QImage();

    const QImage src = image.convertToFormat(QImage::Format_ARGB32);
    QImage out(src.size(), QImage::Format_Grayscale8);

    for (int y = 0; y < src.height(); ++y)
    {
        const QRgb *in = reinterpret_cast<const QRgb *>(src.constScanLine(y));
        uchar *o = out.scanLine(y);
        for (int x = 0; x < src.width(); ++x)
            o[x] = (qGray(in[x]) >= threshold) ? 255 : 0;   // 講義定義：g >= T 為白
    }
    return out;
}

// ---------- slots ----------

void ImageThreshold::thresholdChanged(int value)
{
    thresholdLabel->setText(QString("閥值：%1").arg(value));
    if (srcImg.isNull())
        return;

    dstImg = binarize(srcImg, value); // 一律對原圖做，所以拉來拉去不會越做越糊
    updatePreview();
}

void ImageThreshold::autoThreshold()
{
    if (srcImg.isNull())
    {
        infoLabel->setText("尚未載入影像");
        return;
    }

    int hist[256];
    histogram(srcImg, hist);
    const int total = srcImg.width() * srcImg.height();
    const int t = otsuThreshold(hist, total);

    int black = 0;
    for (int i = 0; i < t; ++i)   // g < T 的才是黑
        black += hist[i];

    {
        QSignalBlocker blocker(thresholdSlider);
        thresholdSlider->setValue(t);
    }
    thresholdChanged(t); // 旗號被擋掉，手動跑一次讓標籤與預覽同步

    infoLabel->setText(QString("自動閥值 T = %1\n總像素 = %2 x %3 = %4\n黑 %5 / 白 %6")
                           .arg(t)
                           .arg(srcImg.width())
                           .arg(srcImg.height())
                           .arg(total)
                           .arg(black)
                           .arg(total - black));
}

void ImageThreshold::saveImage()
{
    if (dstImg.isNull())
    {
        QMessageBox::information(this, "存檔", "目前沒有影像可以儲存。");
        return;
    }

    QString path = QFileDialog::getSaveFileName(
        this,
        "檔名",
        "binary.png",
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

// ---------- helpers ----------

void ImageThreshold::updatePreview()
{
    if (dstImg.isNull())
    {
        inWin->clear();
        return;
    }

    // 只縮放顯示用的 QPixmap，dstImg 像素不變；
    // 小圖放大用 FastTransformation，像素格子清楚（方便 3x2 測試圖檢查）
    QPixmap pix = QPixmap::fromImage(dstImg);
    const QSize area = inWin->size();
    const bool enlarge = pix.width() < area.width() && pix.height() < area.height();
    pix = pix.scaled(area, Qt::KeepAspectRatio,
                     enlarge ? Qt::FastTransformation : Qt::SmoothTransformation);
    inWin->setPixmap(pix);
}

void ImageThreshold::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updatePreview();
}
