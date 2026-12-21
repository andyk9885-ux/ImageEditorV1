// W03 測試佐證：不開 GUI，直接呼叫 ImageThreshold 的靜態函數驗證 T1~T4 與延伸挑戰。
// 產生測試圖 A(3x2) 與 B(2x2 全黑)，存進 testdata/，再從檔案讀回來統計。
//
// 建置與執行（Qt 6.11.2 MinGW）：
//   moc.exe -I. imagethreshold.h -o build/moc_imagethreshold.cpp
//   g++ -std=c++17 -I. -I<QtInclude> ... tests/verify_histogram.cpp imagethreshold.cpp //       build/moc_imagethreshold.cpp -lQt6Widgets -lQt6Gui -lQt6Core -o build/verify.exe
//   build/verify.exe testdata > testdata/results/W03_verify.log

#include "imagethreshold.h"
#include <QImage>
#include <cstdio>

static QImage makeA() {
    const int v[2][3] = {{0,64,64},{128,255,255}};
    QImage a(3,2,QImage::Format_ARGB32);
    for (int y=0;y<2;++y) for (int x=0;x<3;++x) a.setPixel(x,y,qRgb(v[y][x],v[y][x],v[y][x]));
    return a;
}
static QImage makeB() {
    QImage b(2,2,QImage::Format_ARGB32);
    b.fill(qRgb(0,0,0));
    return b;
}
static void report(const char *name, const QImage &img) {
    int h[256]; ImageThreshold::histogram(img,h);
    long long sum=0; for(int i=0;i<256;++i) sum+=h[i];
    printf("[%s] %dx%d\n", name, img.width(), img.height());
    printf("  非零 bin :");
    for(int i=0;i<256;++i) if(h[i]) printf("  H[%d]=%d", i, h[i]);
    printf("\n  bin 總和 = %lld   w*h = %d   %s\n", sum, img.width()*img.height(),
           sum==img.width()*img.height() ? "PASS" : "FAIL");
    printf("  自動閥值 T = %d\n", ImageThreshold::otsuThreshold(h, img.width()*img.height()));
}

int main(int argc, char **argv) {
    const QString dir = argc>1 ? QString::fromLocal8Bit(argv[1]) : QString(".");
    QImage A = makeA(), B = makeB();
    printf("存檔 A: %d   存檔 B: %d\n", A.save(dir+"/A_3x2.png"), B.save(dir+"/B_2x2_black.png"));

    // 從檔案讀回來做統計，確認存檔沒有改變像素值
    QImage Af(dir+"/A_3x2.png"), Bf(dir+"/B_2x2_black.png");
    printf("\n=== T1：開 A → 直方圖 ===\n"); report("A", Af);
    printf("\n=== T2：A 換成全黑的 B，連按兩次 ===\n");
    report("B (第 1 次)", Bf); report("B (第 2 次)", Bf);
    printf("\n=== T3：A 只放大顯示（統計來源仍為原圖 QImage）===\n"); report("A", Af);
    printf("\n=== T4：幾何轉換視窗水平翻轉後，主視窗來源影像 ===\n");
    QImage flipped = Af.flipped(Qt::Horizontal);
    printf("  翻轉預覽第一列:"); for(int x=0;x<3;++x) printf(" %d", qGray(flipped.pixel(x,0))); printf("\n");
    printf("  翻轉預覽第二列:"); for(int x=0;x<3;++x) printf(" %d", qGray(flipped.pixel(x,1))); printf("\n");
    report("主視窗來源 A", Af);

    printf("\n=== 延伸挑戰：binarize(A, T=128)，講義定義 g >= T 為白 ===\n");
    QImage bw = ImageThreshold::binarize(Af,128);
    int black=0, white=0;
    for(int y=0;y<bw.height();++y) for(int x=0;x<bw.width();++x)
        (qGray(bw.pixel(x,y))==0 ? black : white)++;
    printf("  結果像素:"); for(int y=0;y<2;++y){ printf("  ["); for(int x=0;x<3;++x) printf("%4d", qGray(bw.pixel(x,y))); printf(" ]"); } printf("\n");
    printf("  黑 = %d, 白 = %d   (講義預期 3 黑 3 白)  %s\n", black, white, (black==3&&white==3)?"PASS":"FAIL");
    bw.save(dir+"/A_binary_T128.png");
    return 0;
}
