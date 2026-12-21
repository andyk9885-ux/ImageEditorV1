#ifndef IMAGETHRESHOLD_H
#define IMAGETHRESHOLD_H

#include <QImage>
#include <QWidget>

class QLabel;
class QPushButton;
class QSlider;

// V3 挑戰：影像二元閥值化視窗（左側控制、右側預覽），結構比照 ImageTransform
class ImageThreshold : public QWidget
{
    Q_OBJECT

public:
    explicit ImageThreshold(QWidget *parent = nullptr);
    ~ImageThreshold() override;

    // 由主視窗交接影像：重設基準、自動挑一次閥值
    void setImage(const QImage &image);

    // ---------- 純影像運算（不碰介面）：主視窗與本視窗共用同一份程式碼 ----------

    // 統計 256 個灰階的出現次數。
    // 一律以傳進來的原始 QImage 取像素，與顯示用的縮放 QPixmap 無關。
    static void histogram(const QImage &image, int hist[256]);

    // Otsu 自動閥值：在直方圖上找「類間變異數」最大的切點，
    // 回傳可直接餵給 binarize() 的門檻 T（即前景的起始灰階）
    static int otsuThreshold(const int hist[256], int totalPixels);

    // 二元閥值化：依講義定義，灰階值 g >= threshold 畫成白(255)，否則黑(0)
    static QImage binarize(const QImage &image, int threshold);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void thresholdChanged(int value);
    void autoThreshold();
    void saveImage();

private:
    void updatePreview();

    QSlider *thresholdSlider = nullptr;
    QLabel *thresholdLabel = nullptr;
    QLabel *infoLabel = nullptr;
    QPushButton *autoButton = nullptr;
    QPushButton *saveButton = nullptr;
    QLabel *inWin = nullptr;

    QImage srcImg; // 原圖（閥值一律相對它計算，不會累積）
    QImage dstImg; // 目前二值化結果（預覽與存檔都用它）
};

#endif // IMAGETHRESHOLD_H
