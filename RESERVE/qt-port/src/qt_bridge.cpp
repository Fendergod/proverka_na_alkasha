#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QCoreApplication>
#include <QStringList>
#include <QMainWindow>
#include <QWidget>
#include <QGridLayout>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QStyle>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QVector>
#include <QPolygonF>
#include <QIcon>
#include <QMessageBox>
#include <QInputDialog>
#include <QDialog>
#include <QScrollArea>
#include <QDateTime>
#include <QTimer>
#include <QRegularExpression>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <array>
#include <functional>
#include <vector>
#include <algorithm>
#include <cmath>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

extern "C" bool poker_is_valid(int row, int value);
extern "C" bool poker_row_allows_negative(int row);
extern "C" bool poker_is_max_value(int row, int value);
extern "C" bool poker_is_valid_prefix(int row, const char* text);
extern "C" bool poker_has_longer_valid_prefix(int row, const char* text);
extern "C" void poker_recalculate(const int* values, const unsigned char* present, int* output);

static constexpr int R=16, C=12;
static const char* commonCss = R"CSS(
QMainWindow, QWidget#Root { background-color: #000000; }
QWidget#StageFrame { background-color: #000000; border: 1px solid #FFFFFF; }
QWidget#StageFramePort { background-color: #000000; border: 1px solid #FFFFFF; }
QLabel#RoundHdr { background-color: #5C4B99; color: #FFFFFF; font: bold 24pt "Bookman Old Style"; border: 1px solid #000000; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellPos { background-color: #008040; color: #000000; font: 22pt "Impact"; border: 1px solid #003319; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellNeg { background-color: #D50000; color: #000000; font: 22pt "Impact"; border: 1px solid #7F0000; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellMax { background-color: #1BA37A; color: #FFFFFF; font: 22pt "Impact"; border: 1px solid #004D40; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellSelected { background-color: #FFF59D; color: #000000; font: 22pt "Impact"; border: 3px solid #D50000; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcGameTotal { background-color: #000000; color: #FFEA00; font: 24pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcSchool, QLabel#CalcBlack { background-color: #000000; color: #FFEA00; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcBonusCell { background-color: #33691E; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcPenalty { background-color: #8B0000; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QWidget#SepCol { background-color: #00838F; }
QLabel#CellNormal, QLabel#CellZero { background-color: #ECEFF1; color: #000000; font: 22pt "Impact"; border: 1px solid #37474F; padding: 0px; qproperty-alignment: AlignCenter; }
QLineEdit { background: #000000; color: #FFFFFF; border: 1px solid #FFFFFF; font: bold 16pt "Bookman Old Style"; padding: 0px 4px; }
QPushButton { background: transparent; color: #FFFFFF; border: 1px solid #FFFFFF; font: bold 12pt "Bookman Old Style"; padding: 5px; }
)CSS";
static const char* darkCss = R"CSS(
QLabel#CellNormal { background-color: #000000; color: #FFFFFF; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellZero { background-color: transparent; color: #000000; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellPos { background-color: #008040; color: #FFFFFF; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellNeg { background-color: #D50000; color: #000000; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellMax { background-color: #1BA37A; color: #FFFFFF; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcSchool { background-color: #FFFFFF; color: #000000; border: 1px solid #00838F; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcBlack { background-color: #000000; color: #FFEA00; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcBonusCell { background-color: #33691E; color: #FFFFFF; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcPenalty { background-color: #8B0000; color: #FFFFFF; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcGameTotal { background-color: #000000; color: #FFEA00; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QWidget#SepCol { background-color: #00838F; }
)CSS";

class CellLabel final : public QLabel {
    bool darkTheme=false;
public:
    std::function<void()> clicked;
    std::function<void()> doubleClicked;
    explicit CellLabel(QWidget* parent=nullptr):QLabel(parent){setAlignment(Qt::AlignCenter);setMinimumSize(0,0);setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);setFocusPolicy(Qt::StrongFocus);}
    void setDarkTheme(bool value){if(darkTheme!=value){darkTheme=value;update();}}
protected:
    void paintEvent(QPaintEvent* event) override {
        if(darkTheme&&objectName()==QStringLiteral("CellZero")){
            QPainter painter(this);
            const QRect inner=rect().adjusted(1,1,-1,-1);
            painter.fillRect(inner,QColor("#FFFFFF"));
            painter.fillRect(inner,QBrush(QColor("#263238"),Qt::DiagCrossPattern));
        }
        QLabel::paintEvent(event);
    }
    void mousePressEvent(QMouseEvent* e) override { if(e->button()==Qt::LeftButton && clicked) clicked(); QLabel::mousePressEvent(e); }
    void mouseDoubleClickEvent(QMouseEvent* e) override { if(e->button()==Qt::LeftButton && doubleClicked){doubleClicked();e->accept();return;} QLabel::mouseDoubleClickEvent(e); }
};

class DoubleClickButton final : public QPushButton {
public:
    std::function<void()> doubleClicked;
    explicit DoubleClickButton(QWidget* parent=nullptr):QPushButton(parent){}
protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if(event->button()==Qt::LeftButton&&doubleClicked){doubleClicked();event->accept();return;}
        QPushButton::mouseDoubleClickEvent(event);
    }
};

class VectorKeyButton final : public QPushButton {
    QString label;
public:
    explicit VectorKeyButton(QString text,QWidget* parent=nullptr)
        :QPushButton(parent),label(std::move(text)){
        setMinimumSize(0,0);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        setCursor(Qt::PointingHandCursor);
        setStyleSheet("background-color:#3E4147;border:1px solid #1C1E22;");
    }
protected:
    void paintEvent(QPaintEvent* event) override {
        QPushButton::paintEvent(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing,true);
        const qreal u=qMin(width(),height());
        const qreal cx=width()/2.0,cy=height()/2.0;
        if(label==QStringLiteral("−")){
            const qreal mw=qMin(width()*.52,66.0);
            const qreal mh=qMax(16.0,qMin(width(),height())*.18);
            p.setPen(QPen(QColor("#FFFFFF"),4.5,Qt::SolidLine,Qt::RoundCap,Qt::MiterJoin));
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(cx-mw/2,cy-mh/2,mw,mh));
        }else if(label==QStringLiteral("⌫")){
            const qreal bw=qMin(width()*.56,68.0);
            const qreal bh=qMin(height()*.42,46.0);
            const qreal tip=bw*.32;
            QPolygonF a;
            a<<QPointF(cx-bw/2,cy)<<QPointF(cx-bw/2+tip,cy-bh/2)
             <<QPointF(cx+bw/2,cy-bh/2)<<QPointF(cx+bw/2,cy+bh/2)
             <<QPointF(cx-bw/2+tip,cy+bh/2);
            p.setPen(QPen(QColor("#FFFFFF"),4.5,Qt::SolidLine,Qt::RoundCap,Qt::MiterJoin));
            p.setBrush(Qt::NoBrush);p.drawPolygon(a);
            const qreal crossX=cx+tip*.35;
            const qreal crossR=bh*.24;
            p.drawLine(QPointF(crossX-crossR,cy-crossR),QPointF(crossX+crossR,cy+crossR));
            p.drawLine(QPointF(crossX-crossR,cy+crossR),QPointF(crossX+crossR,cy-crossR));
        }else if(label==QStringLiteral("↑")||label==QStringLiteral("↓")||label==QStringLiteral("←")||label==QStringLiteral("→")){
            QPolygonF a;
            const qreal aw=(label==QStringLiteral("←")||label==QStringLiteral("→"))?width()*.56:width()*.46;
            const qreal ah=(label==QStringLiteral("←")||label==QStringLiteral("→"))?height()*.46:height()*.56;
            const qreal head=(label==QStringLiteral("←")||label==QStringLiteral("→"))?aw*.44:ah*.44;
            const qreal shaft=(label==QStringLiteral("←")||label==QStringLiteral("→"))?ah*.23:aw*.23;
            if(label==QStringLiteral("←")){
                a<<QPointF(cx-aw/2,cy)<<QPointF(cx-aw/2+head,cy-ah/2)
                 <<QPointF(cx-aw/2+head,cy-shaft)<<QPointF(cx+aw/2,cy-shaft)
                 <<QPointF(cx+aw/2,cy+shaft)<<QPointF(cx-aw/2+head,cy+shaft)
                 <<QPointF(cx-aw/2+head,cy+ah/2);
            }else if(label==QStringLiteral("→")){
                a<<QPointF(cx+aw/2,cy)<<QPointF(cx+aw/2-head,cy-ah/2)
                 <<QPointF(cx+aw/2-head,cy-shaft)<<QPointF(cx-aw/2,cy-shaft)
                 <<QPointF(cx-aw/2,cy+shaft)<<QPointF(cx+aw/2-head,cy+shaft)
                 <<QPointF(cx+aw/2-head,cy+ah/2);
            }else if(label==QStringLiteral("↑")){
                a<<QPointF(cx,cy-ah/2)<<QPointF(cx-aw/2,cy-ah/2+head)
                 <<QPointF(cx-shaft,cy-ah/2+head)<<QPointF(cx-shaft,cy+ah/2)
                 <<QPointF(cx+shaft,cy+ah/2)<<QPointF(cx+shaft,cy-ah/2+head)
                 <<QPointF(cx+aw/2,cy-ah/2+head);
            }else{
                a<<QPointF(cx,cy+ah/2)<<QPointF(cx-aw/2,cy+ah/2-head)
                 <<QPointF(cx-shaft,cy+ah/2-head)<<QPointF(cx-shaft,cy-ah/2)
                 <<QPointF(cx+shaft,cy-ah/2)<<QPointF(cx+shaft,cy+ah/2-head)
                 <<QPointF(cx+aw/2,cy+ah/2-head);
            }
            p.setPen(QPen(QColor("#FFFFFF"),4.5,Qt::SolidLine,Qt::RoundCap,Qt::MiterJoin));
            p.setBrush(Qt::NoBrush);p.drawPolygon(a);
        }else{
            QFont font("Impact",qMax(18,int(u*.74)));
            p.setFont(font);p.setPen(QColor("#FFFFFF"));
            p.drawText(rect(),Qt::AlignCenter,label);
        }
    }
};

class QuickToggleButton final : public QPushButton {
    QString kind;
    std::function<bool()> active,darkMode;
public:
    QuickToggleButton(QString buttonKind,std::function<bool()> isActive,
                      std::function<bool()> isDark,QWidget* parent=nullptr)
        :QPushButton(parent),kind(std::move(buttonKind)),active(std::move(isActive)),darkMode(std::move(isDark)){
        setMinimumSize(0,0);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        setCursor(Qt::PointingHandCursor);
        setStyleSheet("background-color:#3E4147;border:1px solid #1C1E22;");
    }
protected:
    void paintEvent(QPaintEvent* event) override {
        QPushButton::paintEvent(event);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing,true);
        const bool dark=darkMode&&darkMode();
        const bool on=active&&active();
        const QColor fg=QColor("#FFFFFF");
        const qreal unit=qMin(width(),height());
        const QPointF c=QPointF(width()/2.0,height()/2.0);
        if(kind=="sound"){
            const qreal scale=unit*.92;
            const qreal sx=c.x()-scale*.09;
            QPolygonF speaker;
            speaker<<QPointF(sx-scale*.32,c.y()-scale*.16)
                   <<QPointF(sx-scale*.14,c.y()-scale*.16)
                   <<QPointF(sx+scale*.08,c.y()-scale*.36)
                   <<QPointF(sx+scale*.08,c.y()+scale*.36)
                   <<QPointF(sx-scale*.14,c.y()+scale*.16)
                   <<QPointF(sx-scale*.32,c.y()+scale*.16);
            p.setPen(QPen(fg,4.5,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawPolygon(speaker);
            if(on){
                p.drawArc(QRectF(c.x()-scale*.015,c.y()-scale*.18,scale*.27,scale*.36),-800,1600);
                p.drawArc(QRectF(c.x()-scale*.005,c.y()-scale*.29,scale*.39,scale*.58),-800,1600);
            }else{
                p.setPen(QPen(QColor("#FF5252"),4.5,Qt::SolidLine,Qt::RoundCap));
                const qreal xr=scale*.13;
                const qreal xc=sx+scale*.34;
                p.drawLine(QPointF(xc-xr,c.y()-xr),QPointF(xc+xr,c.y()+xr));
                p.drawLine(QPointF(xc-xr,c.y()+xr),QPointF(xc+xr,c.y()-xr));
            }
        }else{
            const QColor color=QColor("#FFFFFF");
            const qreal scale=unit*.78;
            const qreal inner=scale*(kind=="theme-portrait"?.225:.251);
            const qreal rayStart=scale*.34;
            const qreal rayEnd=scale*.50;
            p.setPen(QPen(color,5.0,Qt::SolidLine,Qt::RoundCap));
            for(int i=0;i<8;i++){
                const qreal a=i*3.141592653589793/4.0;
                p.drawLine(QPointF(c.x()+std::cos(a)*rayStart,c.y()+std::sin(a)*rayStart),
                           QPointF(c.x()+std::cos(a)*rayEnd,c.y()+std::sin(a)*rayEnd));
            }
            if(dark){
                p.setPen(QPen(color,5.0,Qt::SolidLine,Qt::RoundCap));
                p.setBrush(Qt::NoBrush);
            }else{
                p.setPen(Qt::NoPen);
                p.setBrush(color);
            }
            p.drawEllipse(c,inner,inner);
        }
    }
};

class StretchImage final : public QWidget {
    QPixmap image;
public:
    explicit StretchImage(const QString& path,QWidget* parent=nullptr):QWidget(parent),image(path) {
        setMinimumSize(0,0);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform,true);
        if(!image.isNull()) painter.drawPixmap(rect(),image);
    }
};

class ImagePadButton final : public QWidget {
    QPixmap image;
    std::function<void()> onClick;
    std::function<void()> onDoubleClick;
    bool highlighted=false;
    bool borderEnabled=true;
    bool keepAspect=true;
    int goldKind=-1;
    int glyphIndex=0;
    static QPixmap trimmed(const QPixmap& source){
        if(source.isNull())return source;
        const QImage img=source.toImage().convertToFormat(QImage::Format_ARGB32);
        int minX=img.width(),minY=img.height(),maxX=-1,maxY=-1;
        for(int y=0;y<img.height();++y)for(int x=0;x<img.width();++x){
            const QColor c=img.pixelColor(x,y);
            if(c.alpha()>20&&(c.red()>15||c.green()>15||c.blue()>15)){
                minX=qMin(minX,x);minY=qMin(minY,y);maxX=qMax(maxX,x);maxY=qMax(maxY,y);
            }
        }
        if(maxX>minX&&maxY>minY)return source.copy(QRect(minX,minY,maxX-minX+1,maxY-minY+1));
        return source;
    }
public:
    ImagePadButton(const QString& path,std::function<void()> callback,QWidget* parent=nullptr,bool trim=true,bool keepAspectRatio=true,int drawnKind=-1)
        :QWidget(parent),image(path),onClick(std::move(callback)),keepAspect(keepAspectRatio),goldKind(drawnKind){
        if(trim)image=trimmed(image);
        setMinimumSize(0,0);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        setCursor(Qt::PointingHandCursor);
    }
    void setImage(const QString& path,bool trim=true){image.load(path);if(trim)image=trimmed(image);update();}
    void setGlyphIndex(int value){glyphIndex=value;update();}
    void setHighlighted(bool value){highlighted=value;update();}
    void setBorder(bool value){borderEnabled=value;update();}
    void setDoubleClickAction(std::function<void()> callback){onDoubleClick=std::move(callback);}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing,true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform,true);
        if(goldKind>=0){
            const qreal side=qMin(width(),height());
            if(side>2){
                const QRectF outer((width()-side*.94)/2,(height()-side*.94)/2,side*.94,side*.94);
                const QRectF inner=outer.adjusted(side*.075,side*.075,-side*.075,-side*.075);
                QLinearGradient rim(outer.topLeft(),outer.bottomRight());
                rim.setColorAt(0,QColor("#FFF4B0"));rim.setColorAt(.22,QColor("#D69A25"));
                rim.setColorAt(.48,QColor("#FFF0A0"));rim.setColorAt(.72,QColor("#8C5410"));rim.setColorAt(1,QColor("#F7D66B"));
                painter.setPen(QPen(QColor("#5B390D"),side*.018));painter.setBrush(rim);painter.drawEllipse(outer);
                QLinearGradient glass(inner.topLeft(),inner.bottomRight());
                glass.setColorAt(0,QColor("#303A35"));glass.setColorAt(.42,QColor("#050807"));glass.setColorAt(1,QColor("#111C16"));
                painter.setPen(QPen(QColor("#F8D56A"),side*.018));painter.setBrush(glass);painter.drawEllipse(inner);
                painter.setPen(QPen(QColor(255,255,255,55),side*.018));painter.setBrush(Qt::NoBrush);
                painter.drawArc(inner.adjusted(side*.055,side*.055,-side*.055,-side*.055),35*16,105*16);
                const QPointF c=inner.center();const qreal u=side*.30;
                QPen green(QColor("#55E56A"),qMax(1.7,side*.035),Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);
                painter.setPen(green);painter.setBrush(Qt::NoBrush);
                if(goldKind==0){
                    painter.drawRoundedRect(QRectF(c.x()-u*.78,c.y()-u*.48,u*1.56,u*.96),u*.12,u*.12);
                    for(int row=0;row<3;row++)for(int col=0;col<6;col++){
                        const qreal x=c.x()-u*.58+col*u*.23,y=c.y()-u*.25+row*u*.23;
                        painter.drawRoundedRect(QRectF(x,y,u*.13,u*.12),u*.025,u*.025);
                    }
                    painter.drawLine(QPointF(c.x()-u*.42,c.y()+u*.65),QPointF(c.x()+u*.42,c.y()+u*.65));
                }else if(goldKind==1){
                    painter.drawArc(QRectF(c.x()-u*.65,c.y()-u*.65,u*1.3,u*1.3),35*16,275*16);
                    painter.drawLine(QPointF(c.x()+u*.55,c.y()-u*.38),QPointF(c.x()+u*.68,c.y()-u*.08));
                    painter.drawLine(QPointF(c.x()+u*.55,c.y()-u*.38),QPointF(c.x()+u*.25,c.y()-u*.35));
                    painter.drawArc(QRectF(c.x()-u*.48,c.y()-u*.48,u*.96,u*.96),215*16,250*16);
                    painter.setFont(QFont("Arial",int(side*.19),QFont::Bold));
                    painter.drawText(QRectF(c.x()-u*.35,c.y()-u*.34,u*.7,u*.68),Qt::AlignCenter,QString::number(glyphIndex+1));
                }else if(goldKind==2){
                    auto die=[&](QRectF r,int n){painter.drawRoundedRect(r,u*.12,u*.12);const qreal d=u*.10;
                        const QPointF pts[6]={{r.left()+r.width()*.25,r.top()+r.height()*.25},{r.right()-r.width()*.25,r.bottom()-r.height()*.25},{r.right()-r.width()*.25,r.top()+r.height()*.25},{r.left()+r.width()*.25,r.bottom()-r.height()*.25},{r.center().x(),r.center().y()},{r.right()-r.width()*.25,r.bottom()-r.height()*.25}};
                        const int patterns[6][6]={{4,-1,-1,-1,-1,-1},{0,1,-1,-1,-1,-1},{0,4,1,-1,-1,-1},{0,2,3,1,-1,-1},{0,2,4,3,1,-1},{0,2,3,1,5,4}};
                        for(int k=0;k<n;k++){painter.setBrush(QColor("#55E56A"));painter.setPen(Qt::NoPen);painter.drawEllipse(pts[patterns[n-1][k]],d,d);}
                        painter.setPen(green);painter.setBrush(Qt::NoBrush);
                    };
                    die(QRectF(c.x()-u*.78,c.y()-u*.48,u*.68,u*.92),2);
                    die(QRectF(c.x()+u*.10,c.y()-u*.44,u*.68,u*.92),5);
                }else if(goldKind==3){
                    QPainterPath broom;broom.moveTo(c.x()-u*.48,c.y()+u*.48);broom.lineTo(c.x()+u*.42,c.y()-.45*u);
                    painter.drawPath(broom);painter.drawLine(QPointF(c.x()+u*.18,c.y()-u*.25),QPointF(c.x()+u*.60,c.y()+u*.18));
                    painter.drawLine(QPointF(c.x()+u*.60,c.y()+u*.18),QPointF(c.x()+u*.35,c.y()+u*.55));
                    painter.drawLine(QPointF(c.x()+u*.35,c.y()+u*.55),QPointF(c.x()+u*.05,c.y()+u*.20));
                    painter.drawLine(QPointF(c.x()+u*.05,c.y()+u*.20),QPointF(c.x()+u*.18,c.y()-.25*u));
                    painter.drawLine(QPointF(c.x()+u*.18,c.y()-.25*u),QPointF(c.x()+u*.60,c.y()+u*.18));
                }else{
                    painter.drawArc(QRectF(c.x()-u*.55,c.y()-u*.55,u*1.1,u*1.1),45*16,270*16);
                    painter.drawLine(QPointF(c.x(),c.y()-u*.78),QPointF(c.x(),c.y()+u*.12));
                }
            }
        }else if(!image.isNull()){
            if(keepAspect){
                const QPixmap scaled=image.scaled(size(),Qt::KeepAspectRatio,Qt::SmoothTransformation);
                painter.drawPixmap((width()-scaled.width())/2,(height()-scaled.height())/2,scaled);
            }else{
                painter.drawPixmap(rect(),image);
            }
        }
        if(borderEnabled){
            painter.setPen(QPen(QColor("#1C1E22"),1));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(rect().adjusted(0,0,-1,-1));
        }
        if(highlighted){
            painter.setPen(QPen(QColor("#D50000"),2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(rect().adjusted(1,1,-1,-1),14,14);
        }
    }
    void mousePressEvent(QMouseEvent* event) override {
        if(event->button()==Qt::LeftButton&&onClick)onClick();
    }
    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if(event->button()==Qt::LeftButton&&onDoubleClick)onDoubleClick();
    }
};


class PremiumActionButton final : public QWidget {
    int kind=0;
    std::function<void()> onClick;
    bool hovered=false, pressed=false;
public:
    PremiumActionButton(int buttonKind,std::function<void()> callback,QWidget* parent=nullptr)
        :QWidget(parent),kind(buttonKind),onClick(std::move(callback)){
        setMinimumSize(0,0);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        setCursor(Qt::PointingHandCursor);setAttribute(Qt::WA_Hover,true);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing,true);
        p.setRenderHint(QPainter::SmoothPixmapTransform,true);
        const qreal side=qMin(width(),height());
        if(side<=2)return;
        p.translate((width()-side)/2.0,(height()-side)/2.0);
        p.scale(side/160.0,side/160.0);
        p.translate(0,pressed?2.0:0.0);

        // Deep shadow and a broad, polished gold bezel.
        p.setPen(Qt::NoPen);
        QRadialGradient drop(80,82,82,80,82);
        drop.setColorAt(0,QColor(0,0,0,0));drop.setColorAt(.78,QColor(0,0,0,35));drop.setColorAt(1,QColor(0,0,0,190));
        p.setBrush(drop);p.drawEllipse(QRectF(1,2,158,158));
        QLinearGradient gold(18,5,143,153);
        gold.setColorAt(0.00,QColor("#FFF9D7"));
        gold.setColorAt(0.10,QColor("#D58A12"));
        gold.setColorAt(0.22,QColor("#FFF1A0"));
        gold.setColorAt(0.38,QColor("#B86C08"));
        gold.setColorAt(0.54,QColor("#FFE58A"));
        gold.setColorAt(0.72,QColor("#A85C05"));
        gold.setColorAt(0.88,QColor("#F9D56A"));
        gold.setColorAt(1.00,QColor("#713A04"));
        p.setPen(QPen(QColor("#5D3100"),1.8));p.setBrush(gold);p.drawEllipse(QRectF(3,3,154,154));

        QLinearGradient brightRim(12,9,147,150);
        brightRim.setColorAt(0,QColor("#FFFBE4"));brightRim.setColorAt(.18,QColor("#FFE18A"));
        brightRim.setColorAt(.42,QColor("#A85E08"));brightRim.setColorAt(.62,QColor("#FFF0A2"));
        brightRim.setColorAt(.84,QColor("#B76C0B"));brightRim.setColorAt(1,QColor("#FFF5C0"));
        p.setPen(QPen(brightRim,2.4));p.setBrush(Qt::NoBrush);p.drawEllipse(QRectF(10,10,140,140));
        p.setPen(QPen(QColor("#704006"),2.0));p.drawEllipse(QRectF(17,17,126,126));
        p.setPen(QPen(QColor("#FFF1B0"),1.1));p.drawEllipse(QRectF(20,20,120,120));

        // Black glass inset with a broad silver-white reflection.
        QRadialGradient glass(QPointF(58,42),112,QPointF(52,36));
        glass.setColorAt(0,QColor("#62666B"));glass.setColorAt(.22,QColor("#303338"));
        glass.setColorAt(.58,QColor("#101114"));glass.setColorAt(.86,QColor("#030405"));glass.setColorAt(1,QColor("#000000"));
        p.setPen(QPen(QColor("#17191C"),2));p.setBrush(glass);p.drawEllipse(QRectF(24,24,112,112));
        p.setPen(QPen(QColor(255,255,255,125),2.0));p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(28,27,104,104),42*16,104*16);
        p.setPen(Qt::NoPen);p.setBrush(QColor(255,255,255,25));p.drawEllipse(QRectF(35,29,79,22));
        p.setPen(QPen(QColor(255,225,155,65),1.0));p.drawArc(QRectF(28,28,104,104),215*16,95*16);
        if(hovered){p.setPen(QPen(QColor(255,236,170,150),1.5));p.setBrush(Qt::NoBrush);p.drawEllipse(QRectF(25,25,110,110));}

        if(kind==0){
            // Glossy green broom with a broad, sculpted brush head.
            p.save();p.translate(80,80);p.rotate(34);p.scale(1.30,1.30);
            QLinearGradient handle(-5,-47,8,18);handle.setColorAt(0,QColor("#D6FF9B"));handle.setColorAt(.20,QColor("#67FF13"));handle.setColorAt(.62,QColor("#19C900"));handle.setColorAt(1,QColor("#087000"));
            p.setPen(QPen(QColor("#064D05"),2.0));p.setBrush(handle);p.drawRoundedRect(QRectF(-6,-48,13,76),6,6);
            p.setPen(QPen(QColor("#D4FF9C"),1.4));p.drawLine(QPointF(-2,-42),QPointF(-2,17));
            QPainterPath head;head.moveTo(-8,7);head.lineTo(8,7);head.lineTo(26,43);
            head.quadTo(29,51,19,55);head.lineTo(-19,55);head.quadTo(-29,51,-26,43);head.closeSubpath();
            QLinearGradient bristles(-22,13,21,55);bristles.setColorAt(0,QColor("#B9FF70"));bristles.setColorAt(.28,QColor("#52F000"));bristles.setColorAt(.72,QColor("#20C900"));bristles.setColorAt(1,QColor("#087000"));
            p.setPen(QPen(QColor("#075408"),2.2));p.setBrush(bristles);p.drawPath(head);
            p.setPen(QPen(QColor(220,255,175,210),1.3));p.drawLine(QPointF(-12,18),QPointF(12,18));
            for(int k=-2;k<=2;k++){p.setPen(QPen(QColor(0,100,0,115),1.0));p.drawLine(QPointF(k*7,25),QPointF(k*9,48));}
            p.restore();
        }else if(kind==1){
            auto pip=[&](const QPointF& pt,qreal r=3.0){
                p.setPen(Qt::NoPen);p.setBrush(QColor(0,0,0,190));p.drawEllipse(pt+QPointF(.9,1.1),r+1.0,r+1.0);
                p.setBrush(QColor("#FFFDF5"));p.drawEllipse(pt,r,r);
                p.setBrush(QColor(255,255,255,135));p.drawEllipse(pt+QPointF(-.7,-.7),r*.38,r*.38);
            };
            auto face=[&](const QPolygonF& poly,int n,const QColor& base,const QColor& light){
                QLinearGradient shade(poly.boundingRect().topLeft(),poly.boundingRect().bottomRight());
                shade.setColorAt(0,light);shade.setColorAt(.45,base);shade.setColorAt(1,QColor(3,4,6));
                p.setPen(QPen(QColor("#FFE7A0"),2.2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(shade);p.drawPolygon(poly);
                p.setPen(QPen(QColor(255,255,255,85),.8));p.setBrush(Qt::NoBrush);p.drawPolygon(poly);
                QVector<QPointF> spots;
                if(n==1)spots={{.5,.5}};
                if(n==2)spots={{.22,.22},{.78,.78}};
                if(n==3)spots={{.22,.22},{.5,.5},{.78,.78}};
                if(n==4)spots={{.22,.22},{.78,.22},{.22,.78},{.78,.78}};
                if(n==5)spots={{.22,.22},{.78,.22},{.5,.5},{.22,.78},{.78,.78}};
                if(n==6)spots={{.22,.18},{.78,.18},{.22,.5},{.78,.5},{.22,.82},{.78,.82}};
                const QPointF a=poly[0],b=poly[1],c=poly[2],d=poly[3];
                for(const QPointF& uv:spots){
                    const QPointF top=a+(b-a)*uv.x(),bottom=d+(c-d)*uv.x();
                    pip(top+(bottom-top)*uv.y(),3.8);
                }
            };
            auto die=[&](qreal x,qreal y,qreal sc,const int nums[3]){
                p.save();p.translate(x,y);p.scale(sc,sc);
                const QPolygonF top{{0,-39},{38,-19},{0,2},{-38,-19}};
                const QPolygonF left{{-38,-19},{0,2},{0,43},{-38,22}};
                const QPolygonF right{{0,2},{38,-19},{38,22},{0,43}};
                face(top,nums[0],QColor("#292B30"),QColor("#50545A"));
                face(left,nums[1],QColor("#111317"),QColor("#30343A"));
                face(right,nums[2],QColor("#1B1D22"),QColor("#41454B"));
                p.setPen(QPen(QColor("#FFF0B7"),2.2));p.setBrush(Qt::NoBrush);
                p.drawLine(top[0],top[1]);p.drawLine(top[1],right[2]);p.drawLine(right[2],right[3]);
                p.drawLine(right[3],left[2]);p.drawLine(left[2],left[3]);p.drawLine(left[3],top[0]);
                p.restore();
            };
            const int a[3]={1,2,4},b[3]={3,5,6};
            die(57,78,1.02,a);die(104,78,1.02,b);
        }else{
            // Bright green power mark, with a soft neon halo.
            p.setPen(QPen(QColor(0,255,30,65),19,Qt::SolidLine,Qt::RoundCap));p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(31,31,98,98),225*16,270*16);
            QLinearGradient neon(31,32,129,129);neon.setColorAt(0,QColor("#A9FF72"));neon.setColorAt(.35,QColor("#42FF00"));neon.setColorAt(.72,QColor("#12D900"));neon.setColorAt(1,QColor("#00821A"));
            p.setPen(QPen(neon,12.5,Qt::SolidLine,Qt::RoundCap));p.drawArc(QRectF(34,34,92,92),225*16,270*16);
            p.setPen(QPen(QColor("#B8FF8A"),11.5,Qt::SolidLine,Qt::RoundCap));p.drawLine(QPointF(80,17),QPointF(80,77));
            p.setPen(QPen(QColor("#078000"),2.0,Qt::SolidLine,Qt::RoundCap));p.drawLine(QPointF(80,22),QPointF(80,75));
        }
    }
    void enterEvent(QEnterEvent*) override {hovered=true;update();}
    void leaveEvent(QEvent*) override {hovered=false;pressed=false;update();}
    void mousePressEvent(QMouseEvent* e) override {if(e->button()==Qt::LeftButton){pressed=true;update();}}
    void mouseReleaseEvent(QMouseEvent* e) override {
        const bool activate=pressed&&rect().contains(e->position().toPoint())&&e->button()==Qt::LeftButton;
        pressed=false;update();if(activate&&onClick)onClick();
    }
};

class AutoFitLineEdit final : public QLineEdit {
    bool portraitMode=false;
    bool darkMode=false;
    bool leader=false;
    void adjustFont() {
        const int availableWidth=qMax(20,int(width()*0.9));
        const int availableHeight=qMax(14,int(height()*0.92));
        const QString value=text().trimmed().isEmpty()?QStringLiteral("ИГРОК-1"):text().trimmed();
        int chosen=7;
        for(int point=qMax(8,int(availableHeight*0.72));point>=7;--point){
            const QFont candidate(QStringLiteral("Bookman Old Style"),point,QFont::Bold);
            const QFontMetrics metrics(candidate);
            if(metrics.horizontalAdvance(value)<=availableWidth&&metrics.ascent()<=availableHeight){
                chosen=point;
                break;
            }
        }
        QFont font(QStringLiteral("Bookman Old Style"),chosen,QFont::Bold);
        setFont(font);
        const QString fontRule=QStringLiteral("font:bold %1pt \"Bookman Old Style\";").arg(chosen);
        QString style;
        if(portraitMode&&darkMode) {
            if(leader) style=QStringLiteral("background-color:qradialgradient(cx:0.5,cy:0.5,radius:0.85,fx:0.5,fy:0.5,stop:0 #FFF9C4,stop:1 #FFE082);color:#000000;border:2px solid #FFB300;border-radius:4px;padding:0px;")+fontRule;
            else style=QStringLiteral("background-color:#FFFFFF;color:#000000;border:1px solid #000000;padding:0px;")+fontRule;
        } else if(leader) {
            style=QStringLiteral("background-color:qradialgradient(cx:0.5,cy:0.5,radius:0.85,fx:0.5,fy:0.5,stop:0 #3E2F00,stop:1 #000000);color:#FFF59D;border:2px solid #FFD54F;border-radius:6px;padding:0px;")+fontRule;
        } else {
            style=QStringLiteral("background-color:#000000;color:#FFEA00;border:%1;padding:0px;").arg(portraitMode?QStringLiteral("1px solid #FFFFFF"):QStringLiteral("none"))+fontRule;
        }
        setStyleSheet(style);
    }
public:
    explicit AutoFitLineEdit(const QString& value,QWidget* parent=nullptr):QLineEdit(value,parent) {
        setAlignment(Qt::AlignCenter);
        setMinimumSize(0,0);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        setFocusPolicy(Qt::ClickFocus);
        QObject::connect(this,&QLineEdit::textChanged,this,[this]{adjustFont();});
        adjustFont();
        QTimer::singleShot(50,this,[this]{adjustFont();});
    }
protected:
    void resizeEvent(QResizeEvent* event) override {
        QLineEdit::resizeEvent(event);
        adjustFont();
    }
public:
    void setPortraitMode(bool value){portraitMode=value;adjustFont();}
    void setDarkMode(bool value){darkMode=value;adjustFont();}
    void setLeader(bool value){leader=value;adjustFont();}
};

class ThemeToggleSwitch final : public QWidget {
public:
    bool isOn=false;
    std::function<void(bool)> onChange;
    explicit ThemeToggleSwitch(bool initial,std::function<void(bool)> callback,QWidget* parent=nullptr)
        :QWidget(parent),isOn(initial),onChange(std::move(callback)){
        setFixedSize(84,38);setCursor(Qt::PointingHandCursor);
    }
protected:
    void mousePressEvent(QMouseEvent* e) override {
        if(e->button()==Qt::LeftButton){isOn=!isOn;update();if(onChange)onChange(isOn);}
        QWidget::mousePressEvent(e);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        QRectF track(2,2,width()-4,height()-4);
        p.setPen(QPen(isOn?QColor("#FFEA00"):QColor("#78909C"),2));
        p.setBrush(isOn?QColor("#5C4B99"):QColor("#B0BEC5"));
        p.drawRoundedRect(track,track.height()/2,track.height()/2);
        const qreal d=track.height()-6;
        const qreal x=isOn?track.right()-d-3:track.left()+3;
        p.setPen(Qt::NoPen);p.setBrush(QColor("#FFFFFF"));p.drawEllipse(QRectF(x,track.top()+3,d,d));
    }
};

class SplashOverlay final : public QWidget {
    QPixmap image;
    std::function<void()> onEnter,onMute,onSettings,onYoutube;
    QTimer pulse;
    double phase=0.0;
    bool muted=true;
    QRectF youtubeRect() const {
        return QRectF(width()*0.01,height()*0.03,width()*0.21,height()*0.09);
    }
    QRectF speakerRect() const {
        const qreal size=qMax(48,int(height()*0.068));
        return QRectF(width()*0.025,height()-size-height()*0.035,size,size);
    }
    QRectF settingsRect() const {
        const qreal size=qMax(48,int(height()*0.068));
        return QRectF(width()-size-width()*0.025,height()-size-height()*0.035,size,size);
    }
    QRectF closeRect() const {
        const qreal size=qMax(48,int(height()*0.0625));
        return QRectF(width()-size-width()*0.025,height()*0.021,size,size);
    }
public:
    SplashOverlay(QWidget* parent,const QPixmap& pix,std::function<void()> enter,
                  std::function<void()> mute,std::function<void()> settings,std::function<void()> youtube)
        :QWidget(parent),image(pix),onEnter(std::move(enter)),onMute(std::move(mute)),onSettings(std::move(settings)),onYoutube(std::move(youtube)) {
        setGeometry(parent->rect());
        setAttribute(Qt::WA_DeleteOnClose,false);
        pulse.setInterval(40);
        QObject::connect(&pulse,&QTimer::timeout,this,[this]{phase+=0.11;update();});
        pulse.start();
        raise();
    }
    void setMuted(bool value){muted=value;update();}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing,true);
        p.setRenderHint(QPainter::SmoothPixmapTransform,true);
        p.fillRect(rect(),Qt::black);
        if(!image.isNull())p.drawPixmap(rect(),image);
        const int h=height(),w=width();
        const int alpha=int(70+110*(0.5+0.5*std::sin(phase)));
        QFont font("Bookman Old Style",qMax(12,int(h*0.021)),QFont::Bold);
        font.setLetterSpacing(QFont::PercentageSpacing,114);
        p.setFont(font);
        p.setPen(QColor(0,0,0,qMin(255,alpha+40)));
        p.drawText(QRectF(0,h*0.772,w,h*0.045).translated(2,2),Qt::AlignCenter,QStringLiteral("НАЖМИТЕ ДЛЯ ВХОДА В ИГРУ"));
        p.setPen(QColor(245,215,127,alpha));
        p.drawText(QRectF(0,h*0.772,w,h*0.045),Qt::AlignCenter,QStringLiteral("НАЖМИТЕ ДЛЯ ВХОДА В ИГРУ"));
        auto drawButton=[&](const QRectF& r){
            p.setPen(QPen(QColor(245,215,127,224),2.5));
            p.setBrush(QColor(15,15,15,199));
            p.drawRoundedRect(r,12,12);
        };
        const QRectF speaker=speakerRect();
        drawButton(speaker);
        const qreal cy=speaker.center().y(),cx=speaker.center().x();
        const qreal soundScale=speaker.width()*.56;
        const QColor soundColor=muted?QColor(255,85,85,245):QColor(245,215,127,245);
        p.setPen(QPen(soundColor,3.0,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.setBrush(soundColor);
        QPolygonF cone;
        cone<<QPointF(cx-soundScale*.44,cy-soundScale*.18)
            <<QPointF(cx-soundScale*.20,cy-soundScale*.18)
            <<QPointF(cx+soundScale*.06,cy-soundScale*.40)
            <<QPointF(cx+soundScale*.06,cy+soundScale*.40)
            <<QPointF(cx-soundScale*.20,cy+soundScale*.18)
            <<QPointF(cx-soundScale*.44,cy+soundScale*.18);
        p.drawPolygon(cone);
        p.setBrush(Qt::NoBrush);
        if(muted){
            p.drawLine(QPointF(cx+soundScale*.18,cy-soundScale*.20),QPointF(cx+soundScale*.46,cy+soundScale*.20));
            p.drawLine(QPointF(cx+soundScale*.46,cy-soundScale*.20),QPointF(cx+soundScale*.18,cy+soundScale*.20));
        }else{
            p.drawArc(QRectF(cx-soundScale*.05,cy-soundScale*.22,soundScale*.34,soundScale*.44),-800,1600);
            p.drawArc(QRectF(cx-soundScale*.02,cy-soundScale*.36,soundScale*.50,soundScale*.72),-800,1600);
        }
        const QRectF gear=settingsRect();
        drawButton(gear);
        const QPointF center=gear.center();
        const qreal gearScale=gear.width()*.56;
        const qreal root=gearScale*.34;
        const qreal tip=gearScale*.49;
        const qreal halfTooth=3.141592653589793/32.0;
        QPolygonF cog;
        for(int toothIndex=0;toothIndex<8;toothIndex++){
            const qreal a=toothIndex*3.141592653589793/4.0;
            const qreal angles[4]={a-3*halfTooth,a-2*halfTooth,a+2*halfTooth,a+3*halfTooth};
            const qreal radii[4]={root,tip,tip,root};
            for(int k=0;k<4;k++)
                cog<<QPointF(center.x()+std::cos(angles[k])*radii[k],
                             center.y()+std::sin(angles[k])*radii[k]);
        }
        p.setPen(QPen(QColor(245,215,127,245),2.8,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPolygon(cog);
        const qreal inner=gearScale*.19;
        p.drawEllipse(QRectF(center.x()-inner,center.y()-inner,2*inner,2*inner));
        const QRectF close=closeRect();
        drawButton(close);
        const qreal cross=close.width()*0.16;
        p.setPen(QPen(QColor(245,215,127,245),2.8,Qt::SolidLine,Qt::RoundCap));
        p.drawLine(QPointF(close.center().x()-cross,close.center().y()-cross),
                   QPointF(close.center().x()+cross,close.center().y()+cross));
        p.drawLine(QPointF(close.center().x()-cross,close.center().y()+cross),
                   QPointF(close.center().x()+cross,close.center().y()-cross));
    }
    void mousePressEvent(QMouseEvent* event) override {
        if(event->button()!=Qt::LeftButton)return;
        if(closeRect().contains(event->position())){qApp->quit();return;}
        if(youtubeRect().contains(event->position())){if(onYoutube)onYoutube();return;}
        if(speakerRect().contains(event->position())){if(onMute)onMute();return;}
        if(settingsRect().contains(event->position())){if(onSettings)onSettings();return;}
        if(onEnter){pulse.stop();onEnter();}
    }
};

class PokerWindow final : public QMainWindow {
    using GridSnapshot=std::array<std::array<QString,C>,R>;
    std::array<std::array<QString,C>,R> cells{};
    std::vector<GridSnapshot> undoStack;
    std::vector<GridSnapshot> redoStack;
    std::array<AutoFitLineEdit*,4> players{};
    std::array<std::array<CellLabel*,C>,R> inputs{};
    std::array<std::array<QLabel*,C>,4> calculated{};
    std::array<QLabel*,C> schoolLabels{}, bonusLabels{}, penaltyLabels{}, roundLabels{};
    std::array<QLabel*,4> totalLabels{};
    int selectedRow=-1, selectedCol=-1;
    bool dark=false;
    bool portrait=false;
    bool autoStep=false;
    bool keySound=false;
    bool muted=false;
    bool replaceOnType=false;
    QTimer autoStepTimer;
    QTimer finishTimer;
    int pendingLeaderPlayer=-1;
    int pendingLeaderScore=0;
    QString sessionId;
    QWidget* rightPanel=nullptr;
    QStackedWidget* rightStack=nullptr;
    QWidget* stageFrame=nullptr;
    QWidget* landscapePanel=nullptr;
    QGridLayout* landscapeGrid=nullptr;
    QWidget* portraitView=nullptr;
    QWidget* portraitControlPanel=nullptr;
    QWidget* portraitTablePanel=nullptr;
    QGridLayout* portraitGrid=nullptr;
    QGridLayout* portraitControlGrid=nullptr;
    QWidget* portraitBottomLabels=nullptr;
    QWidget* portraitKeyboard=nullptr;
    QWidget* portraitRulesOverlay=nullptr;
    StretchImage* portraitRulesImage=nullptr;
    QPushButton* portraitRulesCloseButton=nullptr;
    std::array<std::array<CellLabel*,4>,R> portraitInputs{};
    std::array<QLabel*,4> portraitSchool{},portraitBonus{},portraitPenalty{},portraitRound{},portraitTotal{};
    std::array<AutoFitLineEdit*,4> portraitNames{};
    QLabel* portraitRoundTitle=nullptr;
    QLabel* portraitGameTitle=nullptr;
    int portraitRoundIndex=0;
    bool portraitKeyboardLocked=false;
    ImagePadButton* portraitKeyboardButton=nullptr;
    ImagePadButton* portraitRoundButton=nullptr;
    bool viewOnly=false;
    bool hasViewBackup=false;
    bool backupPortrait=false;
    GridSnapshot backupCells{};
    QStringList backupPlayers;
    int backupSelectedRow=0, backupSelectedCol=0;
    QString backupSessionId;
    QPushButton* leaderCloseButton=nullptr;
    bool returnToSettingsAfterLeader=false;
    SplashOverlay* splashOverlay=nullptr;
    QTimer musicFadeTimer;
    int musicVolume=0;
    bool musicOpened=false;
public:
    ~PokerWindow() override {
        musicFadeTimer.stop();
        if(musicOpened) {
            mciSendStringW(L"stop bgm_track",nullptr,0,nullptr);
            mciSendStringW(L"close bgm_track",nullptr,0,nullptr);
        }
    }
    PokerWindow() {
        setFocusPolicy(Qt::StrongFocus);
        autoStepTimer.setSingleShot(true);
        QObject::connect(&autoStepTimer,&QTimer::timeout,this,[this]{selectedRow=-1;selectedCol=-1;refreshSelection();});
        musicFadeTimer.setInterval(100);
        QObject::connect(&musicFadeTimer,&QTimer::timeout,this,[this]{
            musicVolume=qMin(850,musicVolume+50);
            const std::wstring command=L"setaudio bgm_track volume to "+std::to_wstring(musicVolume);
            mciSendStringW(command.c_str(),nullptr,0,nullptr);
            if(musicVolume>=850)musicFadeTimer.stop();
        });
        finishTimer.setSingleShot(true);
        finishTimer.setInterval(5000);
        QObject::connect(&finishTimer,&QTimer::timeout,this,[this]{
            if(pendingLeaderPlayer>=0 && pendingLeaderScore>200)
                checkLeaderboard(pendingLeaderPlayer,pendingLeaderScore);
            pendingLeaderPlayer=-1;pendingLeaderScore=0;
        });
        setWindowTitle(QStringLiteral("Покер Офлайн"));
        setWindowIcon(QIcon(QCoreApplication::applicationDirPath()+QStringLiteral("/assets/dice.ico")));
        auto* root=new QWidget(this); root->setObjectName("Root"); root->setAutoFillBackground(true); root->setStyleSheet("QWidget#Root{background-color:#000000;}"); setCentralWidget(root);
        auto* outer=new QHBoxLayout(root); outer->setContentsMargins(1,1,1,1); outer->setSpacing(4);
        auto* stage=new QWidget(root); stage->setObjectName("StageFrame"); stage->setAutoFillBackground(true); stage->setStyleSheet("QWidget#StageFrame,QWidget#StageFramePort{background-color:#000000;border:1px solid #FFFFFF;}"); stageFrame=stage;
        auto* stageLay=new QHBoxLayout(stage); stageLay->setContentsMargins(1,1,1,1); stageLay->setSpacing(4);
        auto* left=new QWidget(stage); left->setObjectName("LandscapePanel"); landscapePanel=left; auto* grid=new QGridLayout(left); landscapeGrid=grid; grid->setContentsMargins(0,0,0,0); grid->setSpacing(0);
        grid->setColumnStretch(0,22);
        int col=1;
        for(int p=0;p<4;p++){ for(int k=0;k<3;k++) grid->setColumnStretch(col++,6); if(p<3){auto* sep=new QWidget(left);sep->setObjectName("SepCol");sep->setFixedWidth(5);grid->addWidget(sep,0,col++,23,1);} }
        grid->setRowStretch(0,12); grid->setRowStretch(1,10); for(int r=2;r<23;r++)grid->setRowStretch(r,10);
        auto* leftBackground=new StretchImage(QCoreApplication::applicationDirPath()+QStringLiteral("/assets/icons/left_full.png"),left); grid->addWidget(leftBackground,0,0,23,1);
        auto* top=new QWidget(left); auto* topLay=new QHBoxLayout(top);topLay->setContentsMargins(0,0,0,0);topLay->setSpacing(0);
        int actionButtonIndex=0;
        for(const char* icon:{"icons_btn_dice1.png","icons_btn_dice2.png","icons_btn_power.png"}) {
            const QString name=QString::fromLatin1(icon);
            std::function<void()> action;
            if(name.contains("dice1"))action=[this]{resetGame();};
            else if(name.contains("dice2"))action=[this]{showRules();};
            else action=[this]{openExitMenu();};
            auto* b=new PremiumActionButton(actionButtonIndex++,action,top);
            topLay->addWidget(b,1);
        }
        grid->addWidget(top,0,0,2,1);
        for(int p=0;p<4;p++){
            players[p]=new AutoFitLineEdit(QStringLiteral("ИГРОК-%1").arg(p+1),left);
            players[p]->setMinimumHeight(34);
            QObject::connect(players[p],&QLineEdit::textChanged,this,[this]{saveAutosave();});
            grid->addWidget(players[p],0,1+p*4,1,3);
            for(int k=0;k<3;k++){auto* h=new QLabel(QString::number(k+1),left);h->setObjectName("RoundHdr");h->setMinimumSize(0,0);h->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);grid->addWidget(h,1,1+p*4+k);}
        }
        const QStringList rowLabels={"1","2","3","4","5","6","ШКОЛА","7","8","9","10","11","12","13","14","15","16","БОНУС","ШТРАФ","ИТОГ РАУНДА","ИТОГ ИГРЫ"};
        for(int rr=0;rr<rowLabels.size();rr++){
            int gr=rr+2;
            if(rr<=5 || (rr>=7 && rr<=16)){
                const int dataRow = rr<=5 ? rr : rr-1;
                for(int c=0;c<C;c++){
                    auto* cell=new CellLabel(left); cell->setObjectName("CellNormal"); inputs[dataRow][c]=cell;
                    cell->clicked=[this,dataRow,c]{selectCell(dataRow,c);};
                    cell->doubleClicked=[this,dataRow,c]{if(dataRow==11||dataRow==12)cycleStreetCell(dataRow,c);else{selectCell(dataRow,c);enterKey(QStringLiteral("0"));}};
                    grid->addWidget(cell,gr,1+c+(c/3)*1);
                }
            } else if(rr==20) {
                for(int p=0;p<4;p++){
                    auto* total=new QLabel("",left);total->setObjectName("CalcGameTotal");total->setAlignment(Qt::AlignCenter);total->setMinimumSize(0,0);total->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
                    totalLabels[p]=total;grid->addWidget(total,gr,1+p*4,1,3);
                }
            } else {
                for(int c=0;c<C;c++){
                    auto* cell=new QLabel(left); cell->setAlignment(Qt::AlignCenter);cell->setMinimumSize(0,0);cell->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
                    const char* style=rr==6?"CalcSchool":rr==17?"CalcBonusCell":rr==18?"CalcPenalty":"CalcBlack";
                    cell->setObjectName(style);
                    if(rr==6)schoolLabels[c]=cell; else if(rr==17)bonusLabels[c]=cell; else if(rr==18)penaltyLabels[c]=cell; else roundLabels[c]=cell;
                    grid->addWidget(cell,gr,1+c+(c/3)*1);
                }
            }
        }
        stageLay->addWidget(left,74);
        rightStack=new QStackedWidget(stage);
        rightStack->setMinimumSize(0,0);
        rightStack->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        rightPanel=rightStack;
        auto* padWidget=new QWidget(rightStack);
        auto* pad=new QGridLayout(padWidget);
        pad->setContentsMargins(0,0,0,0);
        pad->setSpacing(2);
        for(int c=0;c<3;c++)pad->setColumnStretch(c,1);
        for(int r=0;r<6;r++)pad->setRowStretch(r,1);
        const char* keys[4][3]={{"7","8","9"},{"4","5","6"},{"1","2","3"},{"−","0","⌫"}};
        for(int r=0;r<4;r++)for(int c=0;c<3;c++){
            auto* b=new VectorKeyButton(QString::fromUtf8(keys[r][c]),padWidget);
            pad->addWidget(b,r,c);
            QObject::connect(b,&QPushButton::clicked,this,[this,key=QString::fromUtf8(keys[r][c])]{enterKey(key);});
        }
        auto* soundButton=new QuickToggleButton(QStringLiteral("sound"),[this]{return keySound;},[this]{return dark;},padWidget);
        pad->addWidget(soundButton,4,0);
        QObject::connect(soundButton,&QPushButton::clicked,this,[this,soundButton]{
            if(viewOnly)return;
            keySound=!keySound;saveSettings();
            if(keySound)playKeySound(true);
            soundButton->update();
        });
        auto addArrow=[&](const QString& glyph,int row,int column,int dr,int dc){
            auto* button=new VectorKeyButton(glyph,padWidget);
            pad->addWidget(button,row,column);
            QObject::connect(button,&QPushButton::clicked,this,[this,dr,dc]{move(dr,dc);});
        };
        addArrow(QStringLiteral("↑"),4,1,-1,0);
        auto* themeButton=new QuickToggleButton(QStringLiteral("theme"),[this]{return dark;},[this]{return dark;},padWidget);
        pad->addWidget(themeButton,4,2);
        QObject::connect(themeButton,&QPushButton::clicked,this,[this,soundButton,themeButton]{
            if(viewOnly)return;
            dark=!dark;applyTheme();saveSettings();
            soundButton->update();themeButton->update();
        });
        addArrow(QStringLiteral("←"),5,0,0,-1);
        addArrow(QStringLiteral("↓"),5,1,1,0);
        addArrow(QStringLiteral("→"),5,2,0,1);
        rightStack->addWidget(padWidget);
        auto* rulesWidget=new QWidget(rightStack);
        auto* rulesLayout=new QVBoxLayout(rulesWidget);
        rulesLayout->setContentsMargins(0,0,0,0);
        auto* rulesImage=new StretchImage(QCoreApplication::applicationDirPath()+QStringLiteral("/assets/icons/rules.png"),rulesWidget);
        rulesLayout->addWidget(rulesImage);
        rightStack->addWidget(rulesWidget);
        rightStack->setCurrentIndex(0);
        stageLay->addWidget(rightStack,26);
        buildPortraitView();
        stage->setGeometry(root->rect());
        loadSettings();restoreAutosave();applyTheme();setOrientation(portrait);if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_PORTRAIT")==1)setOrientation(true);
        if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_KEYPAD")==1&&portraitKeyboard){portraitKeyboard->show();fitPortraitKeyboard();}
        if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_GAMEPLAY")==1){
            const int sampleValues[6]={1,4,6,8,10,12};
            const int sampleColumn=portrait?portraitRoundIndex:0;
            for(int row=0;row<6;row++){
                selectedRow=row;selectedCol=sampleColumn;replaceOnType=true;
                enterKey(QString::number(sampleValues[row]));
            }
            selectedRow=0;selectedCol=sampleColumn;
        }
        refreshSelection();recalculate();
        setFocus(Qt::OtherFocusReason);
        if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_SETTINGS")==1)
            QTimer::singleShot(0,this,[this]{showSplash();QTimer::singleShot(150,this,[this]{openSettings();});});
        else if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_EXIT_MENU")==1)
            QTimer::singleShot(0,this,[this]{openExitMenu();});
        else if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_RULES")==1)
            QTimer::singleShot(0,this,[this]{showRules();});
        else if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_SPLASH")==1)
            QTimer::singleShot(0,this,[this]{showSplash();});
        else if(qEnvironmentVariableIntValue("POKER_QT_SMOKE_TEST")!=1)
            QTimer::singleShot(0,this,[this]{showSplash();});
    }
private:
    void buildPortraitView(){
        portraitView=new QWidget(stageFrame);
        portraitView->setObjectName("PortraitPanel");
        portraitView->setStyleSheet("QWidget#PortraitPanel{background-color:#000000;}");
        portraitView->setAutoFillBackground(true);
        auto* outer=new QHBoxLayout(portraitView);
        outer->setContentsMargins(2,2,2,2);
        outer->setSpacing(0);
        auto* controls=new QWidget(portraitView);
        portraitControlPanel=controls;
        controls->setMinimumWidth(0);
        controls->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        auto* controlGrid=new QGridLayout(controls);
        portraitControlGrid=controlGrid;
        controlGrid->setContentsMargins(0,0,0,0);
        controlGrid->setSpacing(0);
        auto* bg=new StretchImage(QCoreApplication::applicationDirPath()+QStringLiteral("/assets/icons/left_full2.png"),controls);
        controlGrid->addWidget(bg,0,0,23,1);
        for(int r=0;r<23;r++)controlGrid->setRowStretch(r,r==0?13:r==1?9:10);
        auto addIcon=[this](QWidget* parent,const QString& file,std::function<void()> action,bool keepAspect=true){
            int kind=-1;
            if(file==QStringLiteral("icons_port_kbd.png"))kind=0;
            else if(file.startsWith(QStringLiteral("icons_port_round")))kind=1;
            else if(file==QStringLiteral("icons_btn_dice2.png"))kind=2;
            else if(file==QStringLiteral("icons_port_reset1.png"))kind=3;
            else if(file==QStringLiteral("icons_port_exit1.png"))kind=4;
            auto* button=new ImagePadButton(QString(),action,parent,false,keepAspect,kind);
            button->setBorder(false);
            return button;
        };
        auto* top=new QWidget(controls);
        auto* topRow=new QHBoxLayout(top);
        topRow->setContentsMargins(4,4,4,4);
        topRow->setSpacing(6);
        auto* keyboardButton=addIcon(controls,QStringLiteral("icons_port_kbd.png"),[this]{
            if(viewOnly||!portraitKeyboard)return;
            if(portraitKeyboardLocked){
                portraitKeyboardLocked=false;
                if(portraitKeyboardButton)portraitKeyboardButton->setHighlighted(false);
            }
            const bool show=portraitKeyboard->isHidden();
            portraitKeyboard->setVisible(show);
            if(show)fitPortraitKeyboard();
        });
        portraitKeyboardButton=keyboardButton;
        keyboardButton->setDoubleClickAction([this,keyboardButton]{
            if(viewOnly)return;
            portraitKeyboardLocked=!portraitKeyboardLocked;
            if(portraitKeyboardLocked&&portraitKeyboard)portraitKeyboard->hide();
            keyboardButton->setHighlighted(portraitKeyboardLocked);
        });
        topRow->addWidget(keyboardButton,1);
        portraitRoundButton=addIcon(controls,QStringLiteral("icons_port_round1.png"),[this]{
            if(viewOnly)return;
            if(selectedRow>=0&&selectedRow<R&&selectedCol>=0&&selectedCol<C){
                const QString current=cells[selectedRow][selectedCol].trimmed();
                if(!current.isEmpty()){
                    bool ok=false;
                    const int value=current.toInt(&ok);
                    if(!ok||!poker_is_valid(selectedRow,value))cells[selectedRow][selectedCol].clear();
                }
            }
            portraitRoundIndex=(portraitRoundIndex+1)%3;
            if(selectedCol>=0)selectedCol=(selectedCol/3)*3+portraitRoundIndex;
            refreshPortraitRound();
            refreshSelection();
            recalculate();
        });
        topRow->addWidget(portraitRoundButton,1);
        topRow->addWidget(addIcon(controls,QStringLiteral("icons_btn_dice2.png"),[this]{showRules();}),1);
        controlGrid->addWidget(top,0,0,2,1);
        auto* bottomLabels=new QWidget(controls);
        portraitBottomLabels=bottomLabels;
        bottomLabels->setStyleSheet("background:transparent;");
        auto* bottomLabelLayout=new QVBoxLayout(bottomLabels);
        bottomLabelLayout->setContentsMargins(0,0,0,0);
        bottomLabelLayout->setSpacing(0);
        portraitRoundTitle=new QLabel(QStringLiteral("ИТОГИ РАУНДА №%1").arg(portraitRoundIndex+1),bottomLabels);
        portraitRoundTitle->setAlignment(Qt::AlignCenter);
        portraitRoundTitle->setStyleSheet("background:#FFFFFF;color:#000000;font:bold 16pt \"Bookman Old Style\";border:1px solid #37474F;padding:0px;");
        portraitGameTitle=new QLabel(QStringLiteral("ИТОГИ ИГРЫ"),bottomLabels);
        portraitGameTitle->setAlignment(Qt::AlignCenter);
        portraitGameTitle->setStyleSheet("background:#FFFFFF;color:#000000;font:bold 21pt \"Bookman Old Style\";border:1px solid #37474F;padding:0px;");
        bottomLabelLayout->addWidget(portraitRoundTitle);
        bottomLabelLayout->addWidget(portraitGameTitle);
        controlGrid->addWidget(bottomLabels,21,0,2,1);
        outer->addWidget(controls,48);
        auto* table=new QWidget(portraitView);
        portraitTablePanel=table;
        table->setObjectName("PortraitTablePanel");
        table->setStyleSheet("QWidget#PortraitTablePanel{background-color:#000000;}");
        table->setAutoFillBackground(true);
        table->setMinimumWidth(0);
        table->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        auto* grid=new QGridLayout(table);
        portraitGrid=grid;
        grid->setContentsMargins(0,0,0,0);
        grid->setSpacing(0);
        for(int p=0;p<4;p++)grid->setColumnStretch(p,13);
        for(int r=0;r<23;r++)grid->setRowStretch(r,r==0?13:r==1?9:10);
        auto* topRight=new QWidget(table);
        auto* topRightLayout=new QHBoxLayout(topRight);
        topRightLayout->setContentsMargins(0,5,0,4);
        topRightLayout->setSpacing(2);
        auto* portraitReset=addIcon(topRight,QStringLiteral("icons_port_reset1.png"),[this]{if(!viewOnly)resetGame();},false);
        auto* portraitExit=addIcon(topRight,QStringLiteral("icons_port_exit1.png"),[this]{if(!viewOnly)openExitMenu();},false);
        topRightLayout->addWidget(portraitReset,1);
        topRightLayout->addWidget(portraitExit,1);
        grid->addWidget(topRight,0,0,1,4);
        for(int p=0;p<4;p++){
            auto* name=new AutoFitLineEdit(QStringLiteral("ИГРОК-%1").arg(p+1),table);
            name->setMinimumSize(0,0);
            name->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
            name->setPortraitMode(true);
            portraitNames[p]=name;
            QObject::connect(name,&QLineEdit::textChanged,this,[this,p](const QString& value){
                if(players[p]&&players[p]->text()!=value)players[p]->setText(value);
                saveAutosave();
            });
            grid->addWidget(name,1,p);
        }
        for(int rr=0;rr<21;rr++){
            const int gr=rr+2;
            if(rr<=5||(rr>=7&&rr<=16)){
                const int dataRow=rr<=5?rr:rr-1;
                for(int p=0;p<4;p++){
                    auto* cell=new CellLabel(table);
                    cell->setObjectName("CellNormal");
                    cell->setMinimumSize(0,0);
                    cell->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
                    cell->setStyleSheet("padding:0px;");
                    portraitInputs[dataRow][p]=cell;
                    cell->clicked=[this,dataRow,p]{
                        selectCell(dataRow,p*3+portraitRoundIndex);
                        if(!portraitKeyboardLocked&&portraitKeyboard&&portraitKeyboard->isHidden()){
                            portraitKeyboard->show();
                            fitPortraitKeyboard();
                        }
                    };
                    cell->doubleClicked=[this,dataRow,p]{if(dataRow==11||dataRow==12)cycleStreetCell(dataRow,p*3+portraitRoundIndex);else{selectCell(dataRow,p*3+portraitRoundIndex);enterKey(QStringLiteral("0"));}};
                    grid->addWidget(cell,gr,p);
                }
            }else{
                for(int p=0;p<4;p++){
                    auto* cell=new QLabel(table);
                    cell->setAlignment(Qt::AlignCenter);
                    cell->setMinimumSize(0,0);
                    cell->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
                    const char* style=rr==6?"CalcSchool":rr==17?"CalcBonusCell":rr==18?"CalcPenalty":"CalcBlack";
                    cell->setObjectName(style);
                    cell->setStyleSheet("padding:0px;");
                    if(rr==6)portraitSchool[p]=cell;
                    else if(rr==17)portraitBonus[p]=cell;
                    else if(rr==18)portraitPenalty[p]=cell;
                    else if(rr==19)portraitRound[p]=cell;
                    else portraitTotal[p]=cell;
                    grid->addWidget(cell,gr,p);
                }
            }
        }
        outer->addWidget(table,52);
        portraitKeyboard=new QWidget(portraitView);
        portraitKeyboard->setObjectName("PortraitKeyboard");
        portraitKeyboard->setStyleSheet("QWidget#PortraitKeyboard{background:#1C1E22;border-top:2px solid #FFEA00;}");
        auto* keys=new QGridLayout(portraitKeyboard);
        keys->setContentsMargins(2,2,2,2);
        keys->setSpacing(2);
        for(int c=0;c<7;c++)keys->setColumnStretch(c,1);
        keys->setRowStretch(0,1);
        keys->setRowStretch(1,1);
        auto* minus=new VectorKeyButton(QStringLiteral("−"),portraitKeyboard);
        auto* backspace=new VectorKeyButton(QStringLiteral("⌫"),portraitKeyboard);
        keys->addWidget(minus,0,0);
        keys->addWidget(backspace,1,0);
        QObject::connect(minus,&QPushButton::clicked,this,[this]{enterKey(QStringLiteral("−"));});
        QObject::connect(backspace,&QPushButton::clicked,this,[this]{enterKey(QStringLiteral("⌫"));});
        const char* firstRow[5]={"1","2","3","4","5"};
        const char* secondRow[5]={"6","7","8","9","0"};
        for(int c=0;c<5;c++){
            auto* topKey=new VectorKeyButton(QString::fromLatin1(firstRow[c]),portraitKeyboard);
            auto* bottomKey=new VectorKeyButton(QString::fromLatin1(secondRow[c]),portraitKeyboard);
            keys->addWidget(topKey,0,c+1);
            keys->addWidget(bottomKey,1,c+1);
            QObject::connect(topKey,&QPushButton::clicked,this,[this,key=QString::fromLatin1(firstRow[c])]{enterKey(key);});
            QObject::connect(bottomKey,&QPushButton::clicked,this,[this,key=QString::fromLatin1(secondRow[c])]{enterKey(key);});
        }
        auto* themeButton=new QuickToggleButton(QStringLiteral("theme-portrait"),[this]{return dark;},[this]{return dark;},portraitKeyboard);
        auto* soundButton=new QuickToggleButton(QStringLiteral("sound"),[this]{return keySound;},[this]{return dark;},portraitKeyboard);
        keys->addWidget(themeButton,0,6);
        keys->addWidget(soundButton,1,6);
        QObject::connect(themeButton,&QPushButton::clicked,this,[this,themeButton,soundButton]{
            if(viewOnly)return;
            dark=!dark;applyTheme();saveSettings();
            themeButton->update();soundButton->update();
        });
        QObject::connect(soundButton,&QPushButton::clicked,this,[this,soundButton]{
            if(viewOnly)return;
            keySound=!keySound;saveSettings();
            if(keySound)playKeySound(true);
            soundButton->update();
        });
        portraitKeyboard->hide();
        portraitRulesOverlay=new QWidget(portraitView);
        portraitRulesOverlay->setStyleSheet("background:#000000;");
        portraitRulesImage=new StretchImage(QCoreApplication::applicationDirPath()+QStringLiteral("/assets/icons/rules_port.png"),portraitRulesOverlay);
        portraitRulesCloseButton=new QPushButton(QStringLiteral("✕"),portraitRulesOverlay);
        portraitRulesCloseButton->setCursor(Qt::PointingHandCursor);
        QObject::connect(portraitRulesCloseButton,&QPushButton::clicked,portraitRulesOverlay,&QWidget::hide);
        portraitRulesOverlay->hide();
        portraitView->hide();
    }
    void refreshPortraitRound(){
        if(portraitRoundButton)portraitRoundButton->setGlyphIndex(portraitRoundIndex);
        for(int p=0;p<4;p++)
            if(portraitNames[p]&&players[p])portraitNames[p]->setText(players[p]->text());
        if(portraitRoundTitle)portraitRoundTitle->setText(QStringLiteral("ИТОГИ РАУНДА №%1").arg(portraitRoundIndex+1));
    }
    void fitPortraitRulesOverlay(){
        if(!portraitRulesOverlay||!portraitView)return;
        portraitRulesOverlay->setGeometry(portraitView->rect());
        if(portraitRulesImage)portraitRulesImage->setGeometry(portraitRulesOverlay->rect());
        if(portraitRulesCloseButton){
            const int size=qMax(32,int(portraitRulesOverlay->width()*0.054));
            portraitRulesCloseButton->setFixedSize(size,size);
            portraitRulesCloseButton->setStyleSheet(QString("QPushButton{background:#D50000;color:#FFFFFF;font:bold %1pt 'Bookman Old Style';border:2px solid #FFFFFF;border-radius:5px;padding:0px;} QPushButton:pressed{background:#B71C1C;border:2px solid #FFEA00;}").arg(qMax(10,int(size*0.52))));
            portraitRulesCloseButton->move(portraitRulesOverlay->width()-size-int(portraitRulesOverlay->width()*0.016),int(portraitRulesOverlay->height()*0.011));
            portraitRulesCloseButton->raise();
        }
    }
    void positionLeaderCloseButton(){
        if(!leaderCloseButton||!centralWidget())return;
        const QRect frame=stageFrame?stageFrame->geometry():centralWidget()->rect();
        leaderCloseButton->move(frame.x()+qMax(10,frame.width()-68),frame.y()+14);
    }
    void fitPortraitKeyboard(){
        if(!portraitKeyboard||!portraitView||portraitKeyboard->isHidden()||!portraitBonus[0]||!portraitTotal[0])return;
        if(portraitView->layout())portraitView->layout()->activate();
        if(auto* table=portraitBonus[0]->parentWidget())if(table->layout())table->layout()->activate();
        if(portraitControlGrid)portraitControlGrid->activate();
        if(portraitGrid)portraitGrid->activate();
        int topY=portraitBonus[0]->mapTo(portraitView,QPoint(0,0)).y();
        int bottomY=portraitTotal[0]->mapTo(portraitView,QPoint(0,0)).y()+portraitTotal[0]->height();
        if(topY<=0||bottomY<=topY+10){
            topY=int(portraitView->height()*0.83);
            bottomY=portraitView->height();
        }
        topY=qBound(0,topY,qMax(0,portraitView->height()-1));
        bottomY=qBound(topY+1,bottomY,portraitView->height());
        portraitKeyboard->setGeometry(0,topY,portraitView->width(),bottomY-topY);
        portraitKeyboard->raise();
    }
    void fitGameFonts(){
        if(!stageFrame)return;
        const int boxW=stageFrame->width(),boxH=stageFrame->height();
        if(boxW<=0||boxH<=0)return;
        if(portrait){
            fitPortraitFonts();
            return;
        }
        if(landscapeGrid)landscapeGrid->setColumnMinimumWidth(0,qRound(boxH*0.3021));
        // Landscape uses the original fixed QSS font sizes and row stretches.
    }
    void fitPortraitFonts(){
        if(!portrait||!stageFrame||!portraitGrid)return;
        if(portraitView&&portraitView->layout())portraitView->layout()->activate();
        if(portraitControlPanel&&portraitTablePanel&&portraitControlPanel->height()>0){
            portraitTablePanel->setMinimumHeight(portraitControlPanel->height());
            if(portraitView&&portraitView->layout())portraitView->layout()->activate();
        }
        const int boxW=stageFrame->width(),boxH=stageFrame->height();
        if(boxW<=0||boxH<=0)return;
        const int headerHeight=int(boxH*0.104);
        portraitGrid->setRowMinimumHeight(0,int(headerHeight*0.64));
        portraitGrid->setRowMinimumHeight(1,int(headerHeight*0.36));
        if(portraitControlGrid){
            portraitControlGrid->setRowMinimumHeight(0,int(headerHeight*0.64));
            portraitControlGrid->setRowMinimumHeight(1,int(headerHeight*0.36));
            portraitControlGrid->activate();
        }
        if(portraitBottomLabels&&portraitBottomLabels->layout())portraitBottomLabels->layout()->activate();
        portraitGrid->activate();
        const QString labelBg=dark?QStringLiteral("#000000"):QStringLiteral("#FFFFFF");
        const QString labelFg=dark?QStringLiteral("#FFEA00"):QStringLiteral("#000000");
        const QString labelBorder=dark?QStringLiteral("#FFFFFF"):QStringLiteral("#37474F");
        if(portraitRoundTitle){
            portraitRoundTitle->setStyleSheet(QStringLiteral("background:%1;color:%2;font:bold 16pt \"Bookman Old Style\";border:1px solid %3;padding:0px;").arg(labelBg,labelFg,labelBorder));
            portraitRoundTitle->setFont(QFont(QStringLiteral("Bookman Old Style"),16,QFont::Bold));
        }
        if(portraitGameTitle){
            portraitGameTitle->setStyleSheet(QStringLiteral("background:%1;color:%2;font:bold 21pt \"Bookman Old Style\";border:1px solid %3;padding:0px;").arg(labelBg,labelFg,labelBorder));
            portraitGameTitle->setFont(QFont(QStringLiteral("Bookman Old Style"),21,QFont::Bold));
        }
    }
    void updateStageGeometry(){
        if(!centralWidget()||!stageFrame)return;
        const QRect area=centralWidget()->rect();
        const double targetRatio=portrait?0.6875:(16.0/9.0);
        int boxW=area.width(),boxH=area.height();
        if(double(boxW)/qMax(1,boxH)>targetRatio)boxW=int(boxH*targetRatio);
        else boxH=int(boxW/targetRatio);
        const int x=(area.width()-boxW)/2;
        const int y=(area.height()-boxH)/2;
        stageFrame->setGeometry(x,y,boxW,boxH);
        if(portraitView)portraitView->setGeometry(stageFrame->rect());
        fitGameFonts();
        fitPortraitKeyboard();
        fitPortraitRulesOverlay();
    }
    void setOrientation(bool vertical){
        portrait=vertical;
        if(stageFrame){
            stageFrame->setObjectName(vertical?QStringLiteral("StageFramePort"):QStringLiteral("StageFrame"));
            stageFrame->style()->unpolish(stageFrame);
            stageFrame->style()->polish(stageFrame);
        }
        updateStageGeometry();
        if(landscapePanel)landscapePanel->setVisible(!vertical);
        if(rightPanel)rightPanel->setVisible(!vertical);
        if(portraitView){
            portraitView->setVisible(vertical);
            if(vertical)portraitView->raise();
        }
        if(!vertical&&portraitRulesOverlay)portraitRulesOverlay->hide();
        if(stageFrame)stageFrame->update();
        if(centralWidget())centralWidget()->updateGeometry();
        refreshPortraitRound();
        refreshSelection();
        recalculate();
    }
    QString settingsPath() const {
        QString base=qEnvironmentVariable("APPDATA");
        if(base.isEmpty())base=QDir::homePath();
        return QDir(base).filePath("PokerOfflineRust/poker_settings.json");
    }
    void loadSettings() {
        QFile file(settingsPath());if(!file.exists()||!file.open(QIODevice::ReadOnly))return;
        const auto doc=QJsonDocument::fromJson(file.readAll());
        if(doc.isObject()){const auto o=doc.object();dark=o.value("theme").toString("light")=="dark";portrait=o.value("orientation").toString("landscape")=="portrait";autoStep=o.value("auto_step").toBool(false);keySound=o.value("key_sound").toBool(false);muted=o.value("muted").toBool(true);}
    }
    void saveSettings() {
        QJsonObject settings;
        QFile file(settingsPath());
        if(file.exists()&&file.open(QIODevice::ReadOnly)){const auto doc=QJsonDocument::fromJson(file.readAll());if(doc.isObject())settings=doc.object();}
        settings.insert("muted",muted);
        settings.insert("theme",dark?QString("dark"):QString("light"));
        settings.insert("orientation",portrait?QString("portrait"):QString("landscape"));
        settings.insert("auto_step",autoStep);
        settings.insert("key_sound",keySound);
        const QString path=settingsPath();QDir().mkpath(QFileInfo(path).absolutePath());
        QFile out(path);if(out.open(QIODevice::WriteOnly|QIODevice::Truncate))out.write(QJsonDocument(settings).toJson(QJsonDocument::Indented));
    }
    QString savesPath() const {
        QString base=qEnvironmentVariable("APPDATA");
        if(base.isEmpty())base=QDir::homePath();
        return QDir(base).filePath("PokerOfflineRust/poker_saves.json");
    }
    QJsonArray getSlots() const {
        QFile file(savesPath());
        if(file.exists()&&file.open(QIODevice::ReadOnly)){
            const auto doc=QJsonDocument::fromJson(file.readAll());
            if(doc.isArray()&&doc.array().size()==10)return doc.array();
        }
        QJsonArray saveSlots;for(int i=0;i<10;i++)saveSlots.append(QJsonValue(QJsonValue::Null));
        return saveSlots;
    }
    void setSlots(const QJsonArray& saveSlots) {
        const QString path=savesPath();QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);if(file.open(QIODevice::WriteOnly|QIODevice::Truncate))file.write(QJsonDocument(saveSlots).toJson(QJsonDocument::Indented));
    }
    void saveToSlot(int index) {
        QJsonArray saveSlots=getSlots();
        QStringList realNames;
        QJsonArray names;
        for(int p=0;p<4;p++){
            QString name=players[p]->text().trimmed();
            names.append(name);
            static const QRegularExpression defaultPlayerName(QStringLiteral("^игрок-[1-4]$"),QRegularExpression::CaseInsensitiveOption);
            if(!name.isEmpty()&&!defaultPlayerName.match(name).hasMatch())realNames.append(name);
        }
        QString defaultName=realNames.isEmpty()?QStringLiteral("Партия"):realNames.join("-");
        if(!saveSlots[index].isNull())defaultName=saveSlots[index].toObject().value("name").toString();
        else defaultName+=QStringLiteral(" (")+QDate::currentDate().toString("dd.MM.yy")+QStringLiteral(")");
        QDialog nameDialog(this);
        nameDialog.setWindowTitle(QStringLiteral("НАЗВАНИЕ СОХРАНЕНИЯ"));
        nameDialog.setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
        nameDialog.setMinimumWidth(600);
        nameDialog.setStyleSheet("QDialog{background:#212121;border:3px solid #1565C0;border-radius:10px;} QLabel{border:none;}");
        auto* nameLayout=new QVBoxLayout(&nameDialog);
        nameLayout->setContentsMargins(28,22,28,22);
        nameLayout->setSpacing(14);
        auto* nameTitle=new QLabel(QStringLiteral("НАЗВАНИЕ СОХРАНЕНИЯ"));
        nameTitle->setAlignment(Qt::AlignCenter);
        nameTitle->setStyleSheet("color:#FFEA00;font:bold 18pt 'Bookman Old Style';border:none;");
        nameLayout->addWidget(nameTitle);
        auto* nameInput=new QLineEdit(defaultName);
        nameInput->setMaxLength(65);
        nameInput->setAlignment(Qt::AlignCenter);
        nameInput->setStyleSheet("background:#000;color:#FFEA00;font:bold 16pt 'Bookman Old Style';border:2px solid #00C853;border-radius:6px;padding:8px;");
        nameInput->selectAll();
        nameLayout->addWidget(nameInput);
        auto* nameButtons=new QHBoxLayout();
        nameButtons->setSpacing(18);
        auto* nameOk=new QPushButton(QStringLiteral("ОК"));
        nameOk->setCursor(Qt::PointingHandCursor);
        nameOk->setStyleSheet("background:#008040;color:#FFF;font:bold 15pt 'Bookman Old Style';border:none;border-radius:6px;padding:10px 38px;");
        auto* nameCancel=new QPushButton(QStringLiteral("ОТМЕНА"));
        nameCancel->setCursor(Qt::PointingHandCursor);
        nameCancel->setStyleSheet("background:#D50000;color:#FFF;font:bold 15pt 'Bookman Old Style';border:none;border-radius:6px;padding:10px 28px;");
        QObject::connect(nameOk,&QPushButton::clicked,&nameDialog,&QDialog::accept);
        QObject::connect(nameCancel,&QPushButton::clicked,&nameDialog,&QDialog::reject);
        nameButtons->addStretch(1);nameButtons->addWidget(nameOk);nameButtons->addWidget(nameCancel);nameButtons->addStretch(1);
        nameLayout->addLayout(nameButtons);
        nameInput->setFocus();
        if(nameDialog.exec()!=QDialog::Accepted)return;
        const QString name=nameInput->text().trimmed();
        QJsonArray gridJson;for(int r=0;r<R;r++){QJsonArray row;for(int c=0;c<C;c++)row.append(cells[r][c]);gridJson.append(row);}
        QJsonObject item;item.insert("name",name.isEmpty()?QStringLiteral("Партия #%1").arg(index+1):name);item.insert("grid",gridJson);item.insert("players",names);
        saveSlots[index]=item;setSlots(saveSlots);
    }
    void loadFromSlot(int index) {
        const QJsonObject item=getSlots()[index].toObject();
        if(item.isEmpty())return;
        const QJsonArray gridJson=item.value("grid").toArray();if(gridJson.size()!=R)return;
        for(int r=0;r<R;r++){const QJsonArray row=gridJson[r].toArray();if(row.size()!=C)return;}
        saveState();sessionId=QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");
        for(int r=0;r<R;r++){const QJsonArray row=gridJson[r].toArray();for(int c=0;c<C;c++)cells[r][c]=row[c].toString();}
        const QJsonArray names=item.value("players").toArray();
        for(int p=0;p<4;p++)players[p]->setText(p<names.size()?names[p].toString():QStringLiteral("ИГРОК-%1").arg(p+1));
        refreshSelection();recalculate();saveAutosave();
    }
    bool openSlots(bool saving) {
        bool loaded=false;
        QDialog dialog(this);
        dialog.setWindowTitle(saving?QStringLiteral("Сохранение"):QStringLiteral("Загрузка"));
        dialog.setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
        dialog.setMinimumWidth(720);
        dialog.setStyleSheet("QDialog{background:#212121;border:3px solid #FFEA00;border-radius:10px;} QLabel{border:none;}");
        auto* layout=new QVBoxLayout(&dialog);
        layout->setContentsMargins(26,20,26,20);
        layout->setSpacing(8);
        auto* title=new QLabel(saving?QStringLiteral("СОХРАНИТЬ В СЛОТ (1-10)"):QStringLiteral("ЗАГРУЗИТЬ ПАРТИЮ"));
        title->setAlignment(Qt::AlignCenter);
        title->setStyleSheet("color:#FFEA00;font:bold 18pt 'Bookman Old Style';border:none;margin-bottom:6px;");
        layout->addWidget(title);
        auto* rows=new QVBoxLayout();
        rows->setSpacing(6);
        auto* host=new QWidget(&dialog);
        host->setLayout(rows);
        std::function<void()> rebuild;
        rebuild=[this,&dialog,rows,saving,&rebuild,&loaded]{
            while(QLayoutItem* item=rows->takeAt(0)){
                if(QWidget* widget=item->widget())widget->deleteLater();
                delete item;
            }
            const QJsonArray slotItems=getSlots();
            for(int i=0;i<10;i++){
                const QJsonObject item=slotItems[i].toObject();
                const bool filled=!item.isEmpty();
                auto* frame=new QFrame(&dialog);
                frame->setStyleSheet(QString("QFrame{background:%1;border:1px solid #455A64;border-radius:6px;}").arg(filled?"#263238":"#16181A"));
                auto* line=new QHBoxLayout(frame);
                line->setContentsMargins(12,6,10,6);
                auto* number=new QLabel(QString::number(i+1)+QStringLiteral("."));
                number->setFixedWidth(36);
                number->setStyleSheet(QString("color:%1;font:bold 14pt 'Bookman Old Style';border:none;").arg(filled?"#FFEA00":"#90A4AE"));
                line->addWidget(number);
                auto* name=new QPushButton(filled?item.value("name").toString():QStringLiteral("-ПУСТО-"));
                name->setCursor(Qt::PointingHandCursor);
                name->setStyleSheet(QString("background:transparent;color:%1;font:bold 14pt 'Bookman Old Style';border:none;text-align:center;").arg(filled?"#FFEA00":"#90A4AE"));
                QObject::connect(name,&QPushButton::clicked,&dialog,[this,&dialog,i,filled,saving,&rebuild,&loaded]{
                    if(saving){saveToSlot(i);rebuild();return;}
                    if(!filled)return;
                    loadFromSlot(i);
                    loaded=true;
                    dialog.accept();
                });
                line->addWidget(name,1);
                if(filled){
                    auto* remove=new QPushButton(QStringLiteral("✕"));
                    remove->setFixedSize(34,32);
                    remove->setCursor(Qt::PointingHandCursor);
                    remove->setStyleSheet("background:#B71C1C;color:#FFF;font:bold 13pt 'Bookman Old Style';border:none;border-radius:4px;");
                    QObject::connect(remove,&QPushButton::clicked,&dialog,[this,&dialog,i,&rebuild]{
                        QJsonArray current=getSlots();
                        current[i]=QJsonValue(QJsonValue::Null);
                        setSlots(current);
                        rebuild();
                    });
                    line->addWidget(remove);
                }
                rows->addWidget(frame);
            }
        };
        rebuild();
        auto* scroll=new QScrollArea(&dialog);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidget(host);
        layout->addWidget(scroll);
        auto* back=new QPushButton(QStringLiteral("НАЗАД"));
        back->setCursor(Qt::PointingHandCursor);
        back->setStyleSheet("background:#546E7A;color:#FFF;font:bold 15pt 'Bookman Old Style';border:none;border-radius:6px;padding:10px 36px;margin-top:8px;");
        QObject::connect(back,&QPushButton::clicked,&dialog,&QDialog::reject);
        layout->addWidget(back,0,Qt::AlignCenter);
        dialog.exec();
        return loaded;
    }
    void showRules() {
        if(viewOnly)return;
        if(portrait){
            if(!portraitRulesOverlay)return;
            if(portraitRulesOverlay->isVisible())portraitRulesOverlay->hide();
            else{fitPortraitRulesOverlay();portraitRulesOverlay->show();portraitRulesOverlay->raise();}
            return;
        }
        if(rightStack)rightStack->setCurrentIndex(rightStack->currentIndex()==0?1:0);
    }
    void deleteSlotDialog() {
        const QJsonArray saveSlots=getSlots();QStringList choices;
        for(int i=0;i<10;i++){const QJsonObject item=saveSlots[i].toObject();choices<<QStringLiteral("%1. %2").arg(i+1).arg(item.isEmpty()?QStringLiteral("Пусто"):item.value("name").toString());}
        bool accepted=false;const QString choice=QInputDialog::getItem(this,QStringLiteral("Удаление сохранения"),QStringLiteral("Слот:"),choices,0,false,&accepted);
        if(!accepted)return;
        const int index=choices.indexOf(choice);if(index<0||saveSlots[index].isNull())return;
        if(QMessageBox::question(this,QStringLiteral("Удаление"),QStringLiteral("Удалить выбранное сохранение?"))==QMessageBox::Yes){QJsonArray updated=saveSlots;updated[index]=QJsonValue(QJsonValue::Null);setSlots(updated);}
    }
    void toggleMute() {
        muted=!muted;
        saveSettings();
        if(splashOverlay)splashOverlay->setMuted(muted);
        if(muted){
            musicFadeTimer.stop();
            if(musicOpened)mciSendStringW(L"pause bgm_track",nullptr,0,nullptr);
        }else if(musicOpened){
            mciSendStringW(L"resume bgm_track",nullptr,0,nullptr);
            musicFadeTimer.start();
        }else{
            startBackgroundMusic();
        }
    }
    void stopBackgroundMusic() {
        musicFadeTimer.stop();
        musicOpened=false;
        mciSendStringW(L"stop bgm_track",nullptr,0,nullptr);
        mciSendStringW(L"close bgm_track",nullptr,0,nullptr);
    }
    void startMusicFile(const QString& fileName) {
        if(muted||musicOpened)return;
        const QString path=QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("assets/")+fileName);
        if(!QFile::exists(path))return;
        const std::wstring native=QDir::toNativeSeparators(path).toStdWString();
        mciSendStringW(L"stop bgm_track",nullptr,0,nullptr);
        mciSendStringW(L"close bgm_track",nullptr,0,nullptr);
        const std::wstring open=L"open \""+native+L"\" type mpegvideo alias bgm_track";
        if(mciSendStringW(open.c_str(),nullptr,0,nullptr)!=0)return;
        musicOpened=true;
        musicVolume=250;
        mciSendStringW(L"setaudio bgm_track volume to 250",nullptr,0,nullptr);
        mciSendStringW(L"play bgm_track repeat",nullptr,0,nullptr);
        musicFadeTimer.start();
    }
    void startBackgroundMusic(){startMusicFile(QStringLiteral("intro.mp3"));}
    void startExitMusic(){startMusicFile(QStringLiteral("exit.mp3"));}
    void showSplash() {
        QStringList candidates={QStringLiteral("splash.png"),QStringLiteral("splash.jpg"),QStringLiteral("splash.jpeg")};
        QPixmap pix;
        for(const QString& name:candidates){pix.load(QCoreApplication::applicationDirPath()+QStringLiteral("/assets/")+name);if(!pix.isNull())break;}
        if(pix.isNull())return;
        if(splashOverlay){splashOverlay->deleteLater();splashOverlay=nullptr;}
        if(centralWidget())centralWidget()->hide();
        splashOverlay=new SplashOverlay(this,pix,[this]{
            if(!splashOverlay)return;
            stopBackgroundMusic();
            splashOverlay->hide();
            splashOverlay->deleteLater();
            splashOverlay=nullptr;
            if(centralWidget())centralWidget()->show();
            setFocus(Qt::OtherFocusReason);
        },[this]{
            toggleMute();
        },[this]{
            const bool loaded=openSettings();
            if((loaded||viewOnly)&&splashOverlay){
                stopBackgroundMusic();
                splashOverlay->hide();
                splashOverlay->deleteLater();
                splashOverlay=nullptr;
                if(centralWidget())centralWidget()->show();
                setFocus(Qt::OtherFocusReason);
            }
        },[this]{
            QDesktopServices::openUrl(QUrl(QStringLiteral("https://www.youtube.com/@AlexKloo/playlists")));
            qApp->quit();
        });
        splashOverlay->setMuted(muted);
        splashOverlay->show();
        splashOverlay->raise();
        startBackgroundMusic();
    }
    void openExitMenu() {
        if(viewOnly)return;
        startExitMusic();
        for(;;) {
            int action=0;
            QDialog dialog(this);
            dialog.setWindowTitle(QStringLiteral("Выход"));
            dialog.setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
            dialog.setStyleSheet("QDialog{background:#212121;border:3px solid #00C853;border-radius:10px;} QLabel{border:none;}");
            auto* layout=new QVBoxLayout(&dialog);
            layout->setContentsMargins(32,24,32,24);
            layout->setSpacing(18);
            auto* heading=new QLabel(QStringLiteral("УВЕРЕН, ЧТО НАИГРАЛСЯ ?"));
            heading->setAlignment(Qt::AlignCenter);
            heading->setStyleSheet("color:#FFEA00;font:bold 20pt 'Bookman Old Style';border:none;");
            layout->addWidget(heading);
            auto* grid=new QGridLayout();
            grid->setSpacing(14);
            auto addAction=[&](const QString& label,const QString& color,int row,int column,int selected){
                auto* button=new QPushButton(label);
                button->setMinimumSize(210,56);
                button->setCursor(Qt::PointingHandCursor);
                button->setStyleSheet(QString("background:%1;color:#FFF;font:bold 16pt 'Bookman Old Style';border:none;border-radius:6px;padding:10px 20px;").arg(color));
                QObject::connect(button,&QPushButton::clicked,&dialog,[&dialog,&action,selected]{action=selected;dialog.accept();});
                grid->addWidget(button,row,column);
            };
            addAction(QStringLiteral("СОХРАНИТЬ"),QStringLiteral("#1565C0"),0,0,1);
            addAction(QStringLiteral("ЗАГРУЗИТЬ"),QStringLiteral("#6A1B9A"),0,1,2);
            auto* mainMenu=new QPushButton(QStringLiteral("ГЛАВНОЕ МЕНЮ"));
            mainMenu->setMinimumHeight(56);
            mainMenu->setCursor(Qt::PointingHandCursor);
            mainMenu->setStyleSheet("background:#F5C842;color:#000000;font:bold 16pt 'Bookman Old Style';border:none;border-radius:6px;padding:10px 20px;");
            QObject::connect(mainMenu,&QPushButton::clicked,&dialog,[&dialog,&action]{action=3;dialog.accept();});
            grid->addWidget(mainMenu,1,0,1,2);
            addAction(QStringLiteral("ВЫЙТИ"),QStringLiteral("#D50000"),2,0,4);
            addAction(QStringLiteral("ОСТАТЬСЯ"),QStringLiteral("#008040"),2,1,5);
            layout->addLayout(grid);
            dialog.exec();
            if(action==1){openSlots(true);continue;}
            if(action==2){if(openSlots(false)){stopBackgroundMusic();return;}continue;}
            if(action==3){stopBackgroundMusic();showSplash();return;}
            if(action==4){stopBackgroundMusic();QApplication::quit();return;}
            stopBackgroundMusic();
            return;
        }
    }
    QString leadersPath() const {
        QString base=qEnvironmentVariable("APPDATA");
        if(base.isEmpty())base=QDir::homePath();
        return QDir(base).filePath("PokerOfflineRust/poker_leaders.json");
    }
    QJsonArray getLeaders() const {
        QFile file(leadersPath());
        if(file.exists()&&file.open(QIODevice::ReadOnly)){
            const auto doc=QJsonDocument::fromJson(file.readAll());
            if(doc.isArray())return doc.array();
        }
        return QJsonArray();
    }
    void saveLeaders(const QJsonArray& items) {
        const QString path=leadersPath();QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if(file.open(QIODevice::WriteOnly|QIODevice::Truncate))
            file.write(QJsonDocument(items).toJson(QJsonDocument::Indented));
    }
    bool openSettings() {
        if(viewOnly)return false;
        bool loadedGame=false;
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Настройки"));
        dialog.setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
        dialog.setMinimumWidth(640);
        dialog.setStyleSheet("QDialog{background:#212121;border:3px solid #F5D77F;border-radius:10px;} QLabel{border:none;}");
        auto* layout=new QVBoxLayout(&dialog);
        layout->setContentsMargins(24,18,24,24);
        layout->setSpacing(14);

        auto* header=new QHBoxLayout();
        auto* spacer=new QWidget(&dialog);spacer->setFixedSize(36,36);header->addWidget(spacer);
        auto* heading=new QLabel(QStringLiteral("НАСТРОЙКИ"),&dialog);
        heading->setAlignment(Qt::AlignCenter);
        heading->setStyleSheet("color:#FFEA00;font:bold 20pt 'Bookman Old Style';border:none;");
        header->addWidget(heading,1);
        auto* close=new QPushButton(QStringLiteral("✕"),&dialog);close->setFixedSize(36,36);
        close->setCursor(Qt::PointingHandCursor);
        close->setStyleSheet("background:#D50000;color:#FFFFFF;font:bold 15pt 'Bookman Old Style';border:none;border-radius:6px;");
        header->addWidget(close);QObject::connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);
        layout->addLayout(header);

        auto* load=new QPushButton(QStringLiteral("ЗАГРУЗИТЬ ИГРУ"),&dialog);
        load->setMinimumHeight(52);load->setCursor(Qt::PointingHandCursor);
        load->setStyleSheet("background:#6A1B9A;color:#FFFFFF;font:bold 16pt 'Bookman Old Style';border:none;border-radius:8px;padding:10px 24px;");
        layout->addWidget(load);
        QObject::connect(load,&QPushButton::clicked,&dialog,[this,&dialog,&loadedGame]{dialog.accept();loadedGame=openSlots(false);});

        auto updatePair=[](QLabel* left,QLabel* right,bool state){
            const QString active=QStringLiteral("color:#FFEA00;font:bold 13pt 'Bookman Old Style';border:none;");
            const QString passive=QStringLiteral("color:#78909C;font:bold 13pt 'Bookman Old Style';border:none;");
            left->setStyleSheet(state?passive:active);
            right->setStyleSheet(state?active:passive);
        };
        auto addSettingRow=[&](const QString& leftText,const QString& rightText,bool initial,std::function<void(bool)> changed){
            auto* frame=new QFrame(&dialog);
            frame->setStyleSheet("QFrame{background:#181A1D;border:1px solid #455A64;border-radius:8px;}");
            auto* row=new QHBoxLayout(frame);row->setContentsMargins(16,10,16,10);
            auto* left=new QLabel(leftText,frame);
            auto* right=new QLabel(rightText,frame);
            updatePair(left,right,initial);
            auto* toggle=new ThemeToggleSwitch(initial,[left,right,changed,updatePair](bool on){
                updatePair(left,right,on);
                if(changed)changed(on);
            },frame);
            row->addWidget(left,1,Qt::AlignRight);row->addWidget(toggle);row->addWidget(right,1,Qt::AlignLeft);
            layout->addWidget(frame);
            return std::pair<QLabel*,QLabel*>(left,right);
        };

        addSettingRow(QStringLiteral("СВЕТЛАЯ ТЕМА"),QStringLiteral("ТЁМНАЯ ТЕМА"),dark,[this](bool on){dark=on;applyTheme();saveSettings();});
        addSettingRow(QStringLiteral("ГОРИЗОНТАЛЬНАЯ"),QStringLiteral("ВЕРТИКАЛЬНАЯ"),portrait,[this](bool on){setOrientation(on);saveSettings();});
        addSettingRow(QStringLiteral("РУЧНОЙ ПЕРЕХОД"),QStringLiteral("АВТОПЕРЕХОД"),autoStep,[this](bool on){autoStep=on;saveSettings();});
        addSettingRow(QStringLiteral("ЗВУК КНОПОК: ВЫКЛ"),QStringLiteral("ЗВУК КНОПОК: ВКЛ"),keySound,[this](bool on){keySound=on;saveSettings();if(on)playKeySound(true);});

        auto* leaders=new QPushButton(QStringLiteral("ТАБЛИЦА ЛИДЕРОВ"),&dialog);
        leaders->setMinimumHeight(52);leaders->setCursor(Qt::PointingHandCursor);
        leaders->setStyleSheet("background:#E65100;color:#FFFFFF;font:bold 16pt 'Bookman Old Style';border:none;border-radius:8px;padding:10px 24px;");
        layout->addWidget(leaders);
        QObject::connect(leaders,&QPushButton::clicked,&dialog,[this,&dialog]{
            returnToSettingsAfterLeader=true;dialog.accept();openLeaders();
            if(!hasViewBackup)returnToSettingsAfterLeader=false;
        });
        dialog.exec();
        return loadedGame;
    }
    void openLeaders() {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("Таблица лидеров"));
        dialog.setMinimumWidth(780);
        dialog.setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
        dialog.setStyleSheet("QDialog{background:#212121;border:3px solid #FFEA00;border-radius:10px;}");
        auto* layout=new QVBoxLayout(&dialog);
        layout->setContentsMargins(24,18,24,20);
        layout->setSpacing(8);
        auto* header=new QHBoxLayout();
        auto* spacer=new QWidget();spacer->setFixedSize(36,36);header->addWidget(spacer);
        auto* title=new QLabel(QStringLiteral("ТАБЛИЦА ЛИДЕРОВ (ТОП-10 > 200)"));
        title->setAlignment(Qt::AlignCenter);
        title->setStyleSheet("color:#FFEA00;font:bold 18pt 'Bookman Old Style';border:none;");
        header->addWidget(title,1);
        auto* close=new QPushButton(QStringLiteral("✕"));close->setFixedSize(36,36);
        close->setStyleSheet("background:#D50000;color:#FFF;font:bold 15pt 'Bookman Old Style';border:none;border-radius:6px;");
        header->addWidget(close);QObject::connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);
        layout->addLayout(header);
        auto* rowsHost=new QWidget();auto* rows=new QVBoxLayout(rowsHost);
        rows->setContentsMargins(0,0,0,0);rows->setSpacing(6);
        std::function<void()> rebuildRows;
        rebuildRows=[this,&dialog,rows,&rebuildRows]{
            while(QLayoutItem* item=rows->takeAt(0)){
                if(QWidget* widget=item->widget())widget->deleteLater();
                delete item;
            }
            const QJsonArray leaders=getLeaders();
            for(int i=0;i<10;i++){
                const QJsonObject item=i<leaders.size()?leaders[i].toObject():QJsonObject();
                const bool filled=!item.isEmpty();
                auto* row=new QFrame();
                const QString bg=filled?QStringLiteral("#263238"):QStringLiteral("#16181A");
                const QString fg=filled?QStringLiteral("#FFEA00"):QStringLiteral("#90A4AE");
                row->setStyleSheet(QStringLiteral("QFrame{background:%1;border:1px solid #455A64;border-radius:6px;}").arg(bg));
                auto* line=new QHBoxLayout(row);line->setContentsMargins(12,6,10,6);
                const QString medal=i==0?QStringLiteral("🥇"):i==1?QStringLiteral("🥈"):i==2?QStringLiteral("🥉"):QString::number(i+1)+QStringLiteral(".");
                auto* number=new QLabel(medal);number->setFixedWidth(44);
                number->setStyleSheet(QStringLiteral("color:%1;font:bold 14pt 'Bookman Old Style';border:none;").arg(fg));
                line->addWidget(number);
                if(filled){
                    const QString caption=item.value("title").toString(
                        item.value("player").toString()+QStringLiteral(" (")+item.value("date").toString()+QStringLiteral(")"));
                    auto* open=new QPushButton(caption);open->setCursor(Qt::PointingHandCursor);
                    open->setStyleSheet("background:transparent;color:#FFEA00;font:bold 14pt 'Bookman Old Style';border:none;text-align:center;");
                    QObject::connect(open,&QPushButton::clicked,&dialog,[this,&dialog,item]{
                        dialog.accept();
                        enterLeaderView(item);
                    });
                    line->addWidget(open,1);
                    auto* remove=new QPushButton(QStringLiteral("✕"));remove->setFixedSize(32,30);
                    remove->setCursor(Qt::PointingHandCursor);
                    remove->setStyleSheet("background:#B71C1C;color:#FFF;font:bold 16pt 'Bookman Old Style';border:none;border-radius:4px;");
                    QObject::connect(remove,&QPushButton::clicked,&dialog,[this,rebuildRows,i]{
                        deleteLeader(i);
                        rebuildRows();
                    });
                    line->addWidget(remove);
                }else{
                    auto* empty=new QLabel(QStringLiteral("-ПУСТО-"));empty->setAlignment(Qt::AlignCenter);
                    empty->setStyleSheet("color:#90A4AE;font:bold 14pt 'Bookman Old Style';border:none;");
                    line->addWidget(empty,1);
                }
                rows->addWidget(row);
            }
        };
        rebuildRows();
        auto* scroll=new QScrollArea();scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);scroll->setWidget(rowsHost);
        layout->addWidget(scroll);
        dialog.exec();
    }
    void enterLeaderView(const QJsonObject& record) {
        const QJsonArray grid=record.value("grid").toArray();
        const QJsonArray names=record.value("players").toArray();
        if(grid.size()!=R)return;
        for(int r=0;r<R;r++)if(grid[r].toArray().size()!=C)return;
        if(!hasViewBackup){
            backupCells=cells;
            backupPlayers.clear();
            for(int p=0;p<4;p++)backupPlayers<<players[p]->text();
            backupSelectedRow=selectedRow;backupSelectedCol=selectedCol;
            backupSessionId=sessionId;
            backupPortrait=portrait;
            hasViewBackup=true;
        }
        const bool recordPortrait=record.value("orientation").toString("landscape")=="portrait";
        setOrientation(recordPortrait);
        viewOnly=true;
        for(int r=0;r<R;r++){
            const QJsonArray row=grid[r].toArray();
            for(int c=0;c<C;c++)cells[r][c]=row[c].toString();
        }
        for(int p=0;p<4;p++){
            players[p]->blockSignals(true);
            players[p]->setText(p<names.size()?names[p].toString():QStringLiteral("ИГРОК-%1").arg(p+1));
            players[p]->setReadOnly(true);
            players[p]->blockSignals(false);
            if(portraitNames[p])portraitNames[p]->setReadOnly(true);
        }
        selectedRow=-1;selectedCol=-1;
        refreshSelection();recalculate();
        if(!leaderCloseButton){
            leaderCloseButton=new QPushButton(QStringLiteral("✕"),centralWidget());
            leaderCloseButton->setFixedSize(48,48);
            leaderCloseButton->setCursor(Qt::PointingHandCursor);
            leaderCloseButton->setStyleSheet("background:#D50000;color:#FFFFFF;font:bold 18pt 'Bookman Old Style';border:2px solid #FFFFFF;border-radius:8px;");
            QObject::connect(leaderCloseButton,&QPushButton::clicked,this,[this]{exitLeaderView();});
        }
        positionLeaderCloseButton();
        leaderCloseButton->show();leaderCloseButton->raise();
        finishTimer.stop();pendingLeaderPlayer=-1;pendingLeaderScore=0;
        setFocus(Qt::OtherFocusReason);
    }
    void exitLeaderView() {
        if(!hasViewBackup)return;
        viewOnly=false;
        cells=backupCells;
        for(int p=0;p<4;p++){
            players[p]->blockSignals(true);
            players[p]->setReadOnly(false);
            if(p<backupPlayers.size())players[p]->setText(backupPlayers[p]);
            players[p]->blockSignals(false);
            if(portraitNames[p])portraitNames[p]->setReadOnly(false);
        }
        setOrientation(backupPortrait);
        selectedRow=backupSelectedRow;selectedCol=backupSelectedCol;
        sessionId=backupSessionId;
        hasViewBackup=false;
        if(leaderCloseButton)leaderCloseButton->hide();
        refreshSelection();recalculate();
        finishTimer.stop();pendingLeaderPlayer=-1;pendingLeaderScore=0;
        if(returnToSettingsAfterLeader){returnToSettingsAfterLeader=false;QTimer::singleShot(0,this,[this]{openSettings();});}
    }
    void deleteLeader(int index) {
        QJsonArray items=getLeaders();
        if(index<0||index>=items.size())return;
        items.removeAt(index);
        saveLeaders(items);
    }
    void checkLeaderboard(int playerIndex,int score) {
        if(playerIndex<0||playerIndex>=4||score<=200)return;
        if(sessionId.isEmpty())sessionId=QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");
        int maxScore=0;
        for(int p=0;p<4;p++)maxScore=qMax(maxScore,totalLabels[p]->text().toInt());
        QStringList topNames;
        for(int p=0;p<4;p++){
            if(totalLabels[p]->text().toInt()==maxScore){
                QString name=players[p]->text().trimmed();
                if(name.isEmpty())name=QStringLiteral("ИГРОК-%1").arg(p+1);
                topNames<<name;
            }
        }
        QString playerName=topNames.isEmpty()?players[playerIndex]->text().trimmed():topNames.join("-");
        if(playerName.isEmpty())playerName=QStringLiteral("ИГРОК-%1").arg(playerIndex+1);
        QJsonArray items=getLeaders();
        int existingIndex=-1,oldRank=-1;
        for(int i=0;i<items.size();i++){
            if(items[i].toObject().value("key").toString()==sessionId){existingIndex=i;oldRank=i+1;break;}
        }
        QJsonObject existing=existingIndex>=0?items[existingIndex].toObject():QJsonObject();
        if(!existing.isEmpty()&&score<=existing.value("score").toInt())return;
        if(existing.isEmpty()&&items.size()>=10&&score<=items.last().toObject().value("score").toInt())return;

        static const QRegularExpression defaultName(QStringLiteral("^игрок-[1-4]$"),QRegularExpression::CaseInsensitiveOption);
        QStringList realPlayers;
        QJsonArray snapPlayers;
        for(int p=0;p<4;p++){
            const QString name=players[p]->text().trimmed();
            snapPlayers.append(name);
            if(!name.isEmpty()&&!defaultName.match(name).hasMatch())realPlayers<<name;
        }
        const QString title=(realPlayers.isEmpty()?QStringLiteral("Партия"):realPlayers.join("-"))
            +QStringLiteral(" (")+QDate::currentDate().toString("dd.MM.yy")+QStringLiteral(")");
        QJsonArray snapGrid;
        for(int r=0;r<R;r++){QJsonArray row;for(int c=0;c<C;c++)row.append(cells[r][c]);snapGrid.append(row);}
        QJsonObject record=existing;
        record.insert("key",sessionId);
        record.insert("title",title);
        record.insert("player",playerName);
        record.insert("score",score);
        record.insert("date",QDate::currentDate().toString("dd.MM.yy"));
        record.insert("grid",snapGrid);
        record.insert("players",snapPlayers);
        record.insert("orientation",portrait?QStringLiteral("portrait"):QStringLiteral("landscape"));
        if(existingIndex>=0)items[existingIndex]=record;else items.append(record);
        QList<QJsonObject> sorted;
        for(const auto& item:items)if(item.isObject())sorted.append(item.toObject());
        std::stable_sort(sorted.begin(),sorted.end(),[](const QJsonObject& a,const QJsonObject& b){
            return a.value("score").toInt()>b.value("score").toInt();
        });
        QJsonArray limited;
        for(int i=0;i<sorted.size()&&i<10;i++)limited.append(sorted[i]);
        saveLeaders(limited);
        int newRank=-1;
        for(int i=0;i<limited.size();i++)if(limited[i].toObject().value("key").toString()==sessionId){newRank=i+1;break;}
        if(newRank>0&&(oldRank<0||newRank<oldRank))
            showLeaderCongrats(newRank);
    }
    void showLeaderCongrats(int place) {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("ПОЗДРАВЛЯЮ!"));
        dialog.setMinimumWidth(540);
        dialog.setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint);
        dialog.setStyleSheet("QDialog{background:#212121;border:3px solid #FFEA00;border-radius:10px;}");
        auto* layout=new QVBoxLayout(&dialog);
        layout->setContentsMargins(32,20,32,24);
        layout->setSpacing(14);

        auto* header=new QLabel(QStringLiteral("ПОЗДРАВЛЯЮ!"));
        header->setAlignment(Qt::AlignCenter);
        header->setStyleSheet("color:#FFEA00;font:bold 22pt 'Bookman Old Style';border:none;");
        layout->addWidget(header);

        auto* separator=new QFrame();
        separator->setFixedHeight(2);
        separator->setStyleSheet("background:#FFEA00;border:none;");
        layout->addWidget(separator);

        auto* message=new QLabel(QStringLiteral("ВАША ПАРТИЯ ПОПАЛА\nВ СПИСОК ЛИДЕРОВ\nНА %1 МЕСТО").arg(place));
        message->setAlignment(Qt::AlignCenter);
        message->setStyleSheet("color:#FFFFFF;font:bold 18pt 'Bookman Old Style';border:none;margin-top:4px;margin-bottom:6px;");
        layout->addWidget(message);

        auto* ok=new QPushButton(QStringLiteral("ОК"));
        ok->setMinimumSize(170,52);
        ok->setCursor(Qt::PointingHandCursor);
        ok->setStyleSheet("background:#008040;color:#FFF;font:bold 16pt 'Bookman Old Style';border:none;border-radius:8px;padding:10px 36px;");
        QObject::connect(ok,&QPushButton::clicked,&dialog,&QDialog::accept);
        auto* buttons=new QHBoxLayout();
        buttons->addStretch(1);buttons->addWidget(ok);buttons->addStretch(1);
        layout->addLayout(buttons);

        const QString audio=QDir(QCoreApplication::applicationDirPath()).filePath("assets/fanfare.mp3");
        if(QFile::exists(audio)) {
            const std::wstring path=audio.toStdWString();
            mciSendStringW(L"stop fanfare_track",nullptr,0,nullptr);
            mciSendStringW(L"close fanfare_track",nullptr,0,nullptr);
            const std::wstring open=L"open \""+path+L"\" type mpegvideo alias fanfare_track";
            if(mciSendStringW(open.c_str(),nullptr,0,nullptr)==0) {
                mciSendStringW(L"setaudio fanfare_track volume to 950",nullptr,0,nullptr);
                mciSendStringW(L"play fanfare_track",nullptr,0,nullptr);
            }
        }
        const int dialogResult=dialog.exec();
        mciSendStringW(L"close fanfare_track",nullptr,0,nullptr);
        if(dialogResult==QDialog::Accepted)resetGame();
    }
    QString autosavePath() const {
        QString base=qEnvironmentVariable("APPDATA");
        if(base.isEmpty())base=QDir::homePath();
        return QDir(base).filePath("PokerOfflineRust/poker_autosave.json");
    }
    void saveAutosave() {
        if(viewOnly)return;
        QJsonArray gridJson;
        for(int r=0;r<R;r++){QJsonArray row;for(int c=0;c<C;c++)row.append(cells[r][c]);gridJson.append(row);}
        QJsonArray names;
        for(int p=0;p<4;p++){QString name=players[p]?players[p]->text().trimmed():QString();if(name.isEmpty())name=QStringLiteral("ИГРОК-%1").arg(p+1);names.append(name);}
        QJsonObject payload;payload.insert("grid",gridJson);payload.insert("players",names);payload.insert("session_id",sessionId);
        const QString path=autosavePath();QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);if(file.open(QIODevice::WriteOnly|QIODevice::Truncate))file.write(QJsonDocument(payload).toJson(QJsonDocument::Compact));
    }
    void restoreAutosave() {
        QFile file(autosavePath());if(!file.exists()||!file.open(QIODevice::ReadOnly))return;
        QJsonParseError error;const auto doc=QJsonDocument::fromJson(file.readAll(),&error);
        if(error.error!=QJsonParseError::NoError||!doc.isObject())return;
        const QJsonObject payload=doc.object();sessionId=payload.value("session_id").toString();const QJsonArray gridJson=payload.value("grid").toArray();
        if(gridJson.size()!=R)return;
        for(int r=0;r<R;r++){const QJsonArray row=gridJson[r].toArray();if(row.size()!=C)return;for(int c=0;c<C;c++)cells[r][c]=row[c].toString();}
        const QJsonArray names=payload.value("players").toArray();
        for(int p=0;p<4&&p<names.size();p++)if(!names[p].toString().isEmpty())players[p]->setText(names[p].toString());
    }
    void applyTheme(){
        if(stageFrame)stageFrame->setStyleSheet(QString::fromLatin1(commonCss)+(dark?QString::fromLatin1(darkCss):QString()));
        for(auto* name:players)if(name)name->setDarkMode(dark);
        for(auto* name:portraitNames)if(name)name->setDarkMode(dark);
        fitGameFonts();
        refreshSelection();
    }
    void refreshSelection(){
        auto update=[this](CellLabel* w,int r,int col){
            if(!w)return;
            const QString v=cells[r][col];
            QString style="CellNormal";
            if(r==selectedRow&&col==selectedCol)style="CellSelected";
            else if(v=="0")style="CellZero";
            else if(!v.isEmpty()){bool ok=false;int value=v.toInt(&ok);if(ok&&poker_is_max_value(r,value))style="CellMax";else if(v.startsWith('-'))style="CellNeg";else style="CellPos";}
            w->setObjectName(style);w->setText(v);w->setDarkTheme(dark);w->style()->unpolish(w);w->style()->polish(w);
        };
        for(int r=0;r<R;r++)for(int col=0;col<C;col++)update(inputs[r][col],r,col);
        for(int r=0;r<R;r++)for(int p=0;p<4;p++)update(portraitInputs[r][p],r,p*3+portraitRoundIndex);
        for(int p=0;p<4;p++)if(portraitNames[p]&&players[p])portraitNames[p]->setText(players[p]->text());
    }
    void selectCell(int row,int column){
        if(viewOnly)return;
        autoStepTimer.stop();
        replaceOnType=true;
        if(row==selectedRow&&column==selectedCol){refreshSelection();return;}
        if(selectedRow>=0&&selectedRow<R&&selectedCol>=0&&selectedCol<C){
        const QString current=cells[selectedRow][selectedCol].trimmed();
        if(!current.isEmpty()){
            bool ok=false;const int value=current.toInt(&ok);
            if(!ok||!poker_is_valid(selectedRow,value)){
                cells[selectedRow][selectedCol].clear();recalculate();saveAutosave();
            }
        }
        }
        selectedRow=row;selectedCol=column;setFocus(Qt::OtherFocusReason);refreshSelection();
    }
    void cycleStreetCell(int row,int column){
        if(viewOnly||(row!=11&&row!=12))return;
        if(portrait)column=(column/3)*3+portraitRoundIndex;
        selectCell(row,column);
        const QStringList sequence=row==11?QStringList{QStringLiteral("0"),QStringLiteral("15"),QStringLiteral("30")}:
                                              QStringList{QStringLiteral("0"),QStringLiteral("20"),QStringLiteral("40")};
        const QString current=cells[row][column].trimmed();
        const int index=sequence.indexOf(current);
        const QString next=sequence[index<0?0:(index+1)%sequence.size()];
        saveState();
        cells[row][column]=next;
        selectedRow=-1;selectedCol=-1;
        refreshSelection();recalculate();saveAutosave();
        playKeySound(next==QStringLiteral("30")||next==QStringLiteral("40"));
    }
    void playKeySound(bool maxHit=false) {
        if(!keySound) return;
        const QString appData=qEnvironmentVariable("APPDATA",QDir::homePath());
        const QString soundDir=QDir(appData).filePath("PokerOfflineRust");
        QDir().mkpath(soundDir);
        if(maxHit) {
            const QString mp3=QCoreApplication::applicationDirPath()+QStringLiteral("/assets/wow.mp3");
            if(QFile::exists(mp3)) {
                const std::wstring path=QDir::toNativeSeparators(mp3).toStdWString();
                mciSendStringW(L"stop pokerwow",nullptr,0,nullptr);
                mciSendStringW(L"close pokerwow",nullptr,0,nullptr);
                const std::wstring open=L"open \""+path+L"\" type mpegvideo alias pokerwow";
                if(mciSendStringW(open.c_str(),nullptr,0,nullptr)==0) {
                    mciSendStringW(L"setaudio pokerwow volume to 950",nullptr,0,nullptr);
                    mciSendStringW(L"play pokerwow from 0",nullptr,0,nullptr);
                    return;
                }
            }
        }
        const QString wav=QDir(soundDir).filePath("key_click.wav");
        if(!QFile::exists(wav)) {
            constexpr quint32 rate=22050;
            const quint32 count=static_cast<quint32>(rate*0.025);
            QByteArray data;
            auto put16=[&](quint16 v){data.append(char(v&0xff));data.append(char((v>>8)&0xff));};
            auto put32=[&](quint32 v){data.append(char(v&0xff));data.append(char((v>>8)&0xff));data.append(char((v>>16)&0xff));data.append(char((v>>24)&0xff));};
            data.append("RIFF",4);put32(36+count*2);data.append("WAVEfmt ",8);put32(16);put16(1);put16(1);put32(rate);put32(rate*2);put16(2);put16(16);data.append("data",4);put32(count*2);
            for(quint32 i=0;i<count;i++){
                const double sample=14000.0*(1.0-double(i)/count)*std::sin(2.0*3.141592653589793*780.0*i/rate);
                const qint16 value=static_cast<qint16>(sample);put16(static_cast<quint16>(value));
            }
            QFile out(wav);if(out.open(QIODevice::WriteOnly))out.write(data);
        }
        const std::wstring path=QDir::toNativeSeparators(wav).toStdWString();
        PlaySoundW(path.c_str(),nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT);
    }
    void enterKey(const QString& key){
        if(viewOnly)return;
        autoStepTimer.stop();
        if(selectedRow<0||selectedCol<0){selectedRow=0;selectedCol=portrait?portraitRoundIndex:0;}
        const QString current=cells[selectedRow][selectedCol];
        QString old=current;
        if(key!="⌫"&&replaceOnType)old.clear();
        replaceOnType=false;
        QString next=old;
        if(key=="⌫"){
            if(next.isEmpty())return;
            next.chop(1);
        } else if(key=="−"){
            if(!poker_row_allows_negative(selectedRow))return;
            next=(old=="-")?QString():QString("-");
        } else {
            if(old=="0"||old=="-0") next=key;
            else if(old=="-"&&key=="0") next="0";
            else next+=key;
            const QByteArray utf8=next.toUtf8();
            if(!poker_is_valid_prefix(selectedRow,utf8.constData()))return;
        }
        if(next==current)return;
        saveState();
        cells[selectedRow][selectedCol]=next;
        refreshSelection();recalculate();saveAutosave();
        playKeySound(poker_is_max_value(selectedRow,next.toInt()));
        if(autoStep&&!next.isEmpty()&&next!="-"){
            const QByteArray bytes=next.toUtf8();
            const bool hasLonger=poker_has_longer_valid_prefix(selectedRow,bytes.constData());
            bool ok=false;const int value=next.toInt(&ok);
            const bool exact=ok&&poker_is_valid(selectedRow,value);
            if(!hasLonger)autoStepTimer.start(140);
            else if(exact)autoStepTimer.start(2000);
        }
    }
    void move(int dr,int dc){
        const int baseRow=selectedRow<0?0:selectedRow;
        const int row=(baseRow+dr+R)%R;
        if(portrait){
            const int basePlayer=selectedCol<0?0:selectedCol/3;
            const int player=(basePlayer+dc+4)%4;
            selectCell(row,player*3+portraitRoundIndex);
            return;
        }
        const int baseCol=selectedCol<0?0:selectedCol;
        const int column=(baseCol+dc+C)%C;
        selectCell(row,column);
    }
    void saveState(){if(viewOnly)return;undoStack.push_back(cells);redoStack.clear();}
    void resetGame(){saveState();sessionId=QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");for(auto& row:cells)for(auto& v:row)v.clear();selectedRow=-1;selectedCol=-1;replaceOnType=false;refreshSelection();recalculate();saveAutosave();}
    void setLeaderGlow(QWidget* widget,bool active){
        if(!widget)return;
        if(auto* name=dynamic_cast<AutoFitLineEdit*>(widget)){
            name->setDarkMode(dark);
            name->setLeader(active);
            return;
        }
        if(active){
            if(!widget->graphicsEffect()){
                auto* effect=new QGraphicsDropShadowEffect(widget);
                effect->setBlurRadius(26);
                effect->setOffset(0,0);
                effect->setColor(QColor("#FFD54F"));
                widget->setGraphicsEffect(effect);
            }
        }else if(widget->graphicsEffect()){
            widget->setGraphicsEffect(nullptr);
        }
    }
    void recalculate(){
        int values[R*C]={}; unsigned char present[R*C]={}; int out[C*5+5]={};
        for(int r=0;r<R;r++)for(int c=0;c<C;c++){int i=r*C+c;bool ok=false;values[i]=cells[r][c].toInt(&ok);present[i]=cells[r][c].isEmpty()?0:(ok?1:2);}
        poker_recalculate(values,present,out);
        for(int c=0;c<C;c++){
            int b=c*5;
            const QString school=present[c]||present[C+c]||present[2*C+c]||present[3*C+c]||present[4*C+c]||present[5*C+c]?QString::number(out[b]):QString();
            const QString bonus=out[b+1]?QString::number(out[b+1]):QString();
            const QString penalty=out[b+2]?QString::number(out[b+2]):QString();
            const QString round=out[b+4]?QString::number(out[b+3]):QString();
            if(schoolLabels[c])schoolLabels[c]->setText(school);
            if(bonusLabels[c])bonusLabels[c]->setText(bonus);
            if(penaltyLabels[c])penaltyLabels[c]->setText(penalty);
            if(roundLabels[c])roundLabels[c]->setText(round);
            if(c%3==portraitRoundIndex){
                const int p=c/3;
                if(portraitSchool[p])portraitSchool[p]->setText(school);
                if(portraitBonus[p])portraitBonus[p]->setText(bonus);
                if(portraitPenalty[p])portraitPenalty[p]->setText(penalty);
                if(portraitRound[p])portraitRound[p]->setText(round);
            }
        }
        std::array<bool,4> activePlayers{};
        std::array<int,4> gameTotals{};
        int bestGameTotal=0;
        for(int p=0;p<4;p++){
            bool playerActive=false;
            for(int c=p*3;c<p*3+3;c++)for(int r=0;r<R;r++)playerActive=playerActive||present[r*C+c];
            activePlayers[p]=playerActive;
            gameTotals[p]=out[C*5+p];
            if(playerActive)bestGameTotal=qMax(bestGameTotal,gameTotals[p]);
            const QString total=playerActive?QString::number(gameTotals[p]):QString();
            if(totalLabels[p])totalLabels[p]->setText(total);
            if(portraitTotal[p])portraitTotal[p]->setText(total);
        }
        for(int p=0;p<4;p++){
            const bool leader=activePlayers[p]&&bestGameTotal>0&&gameTotals[p]==bestGameTotal;
            setLeaderGlow(players[p],leader);
            setLeaderGlow(portraitNames[p],leader);
        }
        if(out[C*5+4]==1){
            int bestPlayer=-1,bestScore=200;
            for(int p=0;p<4;p++){
                bool playerActive=false;
                for(int c=p*3;c<p*3+3;c++)for(int r=0;r<R;r++)playerActive=playerActive||present[r*C+c];
                const int score=out[C*5+p];
                if(playerActive&&score>bestScore){bestScore=score;bestPlayer=p;}
            }
            if(bestPlayer>=0){pendingLeaderPlayer=bestPlayer;pendingLeaderScore=bestScore;finishTimer.start();}
            else{finishTimer.stop();pendingLeaderPlayer=-1;pendingLeaderScore=0;}
        }else{finishTimer.stop();pendingLeaderPlayer=-1;pendingLeaderScore=0;}
    }
protected:
    void resizeEvent(QResizeEvent* e) override {
        QMainWindow::resizeEvent(e);
        updateStageGeometry();
        if(leaderCloseButton&&leaderCloseButton->isVisible())positionLeaderCloseButton();
    }
    void keyPressEvent(QKeyEvent* e) override {
        if(viewOnly){if(e->key()==Qt::Key_Escape){exitLeaderView();return;}QMainWindow::keyPressEvent(e);return;}
        if(e->key()>=Qt::Key_0&&e->key()<=Qt::Key_9){enterKey(QString::number(e->key()-Qt::Key_0));return;}
        if(e->key()==Qt::Key_Minus){enterKey("−");return;}
        if(e->key()==Qt::Key_Backspace||e->key()==Qt::Key_Delete){enterKey("⌫");return;}
        if(e->key()==Qt::Key_Up){move(-1,0);return;}
        if(e->key()==Qt::Key_Down||e->key()==Qt::Key_Return||e->key()==Qt::Key_Enter){move(1,0);return;}
        if(e->key()==Qt::Key_Left){move(0,-1);return;}
        if(e->key()==Qt::Key_Right){move(0,1);return;}
        if(e->key()==Qt::Key_Escape){openExitMenu();return;}
        if(e->key()==Qt::Key_F11){if(isFullScreen())showNormal();else showFullScreen();return;}
        QMainWindow::keyPressEvent(e);
    }
};

extern "C" int poker_qt_run(){
    const bool smoke=qEnvironmentVariableIntValue("POKER_QT_SMOKE_TEST")==1;
    const QString smokeLogPath=QStringLiteral("qt-smoke-result.txt");
    auto mark=[&](const QByteArray& value){
        if(!smoke)return;
        QFile log(smokeLogPath);
        if(log.open(QIODevice::WriteOnly|QIODevice::Append)){log.write(value);log.write("\\n");}
    };
    if(smoke){QFile log(smokeLogPath);if(log.open(QIODevice::WriteOnly|QIODevice::Truncate))log.write("entry\\n");}
    int argc=1; char name[]="poker-offline-qt"; char* argv[]={name,nullptr};
    QApplication app(argc,argv);
    mark("qapplication-created");
    PokerWindow window;
    mark("window-constructed");
    window.showFullScreen();
    if(smoke){window.raise();window.activateWindow();}
    mark("window-shown");
    if(smoke){
        QTimer::singleShot(1800,&app,[&app,&window,mark]{
            mark("timer-fired");
            QCoreApplication::processEvents();
            const QString output=qEnvironmentVariable("POKER_QT_SMOKE_OUTPUT",QStringLiteral("qt-smoke.png"));
            QWidget* target=QApplication::activeModalWidget();
            const QPixmap shot=target?target->grab():window.grab();
            const bool saved=!shot.isNull() && shot.save(output,"PNG");
            mark(saved ? QByteArray("screenshot-saved-")+QByteArray::number(shot.width())+"x"+QByteArray::number(shot.height()) : QByteArray("grab-or-save-failed"));
            if(target)target->close();
            app.exit(saved ? 0 : 2);
        });
    }
    mark("enter-event-loop");
    const int result=app.exec();
    mark(QByteArray("event-loop-exited-")+QByteArray::number(result));
    return result;
}
