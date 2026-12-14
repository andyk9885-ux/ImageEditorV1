#ifndef IMAGETRANSFORM_H
#define IMAGETRANSFORM_H

#include <QImage>
#include <QWidget>

class QCheckBox;
class QDial;
class QGroupBox;
class QLabel;
class QPushButton;

// 幾何轉換視窗：左側控制項、右側預覽
class ImageTransform : public QWidget
{
    Q_OBJECT

public:
    explicit ImageTransform(QWidget *parent = nullptr);
    ~ImageTransform() override;

    // 由主視窗交接影像：重設基準、結果與控制項
    void setImage(const QImage &image);

    // 純影像運算（不碰介面），方便說明與驗證
    static QImage mirror(const QImage &image, bool horizontal, bool vertical);
    static QImage rotate(const QImage &image, int angle);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void mirroredImage();
    void rotatedImage();
    void saveImage();

private:
    void updatePreview();

    QGroupBox *mirrorGroup = nullptr;
    QCheckBox *hCheckBox = nullptr;
    QCheckBox *vCheckBox = nullptr;
    QPushButton *mirrorButton = nullptr;
    QPushButton *saveButton = nullptr;
    QDial *rotateDial = nullptr;
    QLabel *angleLabel = nullptr;
    QLabel *inWin = nullptr;

    QImage srcImg; // 旋轉基準（旋鈕角度相對於它）
    QImage dstImg; // 目前轉換結果（預覽與另存都用它）
};

#endif // IMAGETRANSFORM_H
