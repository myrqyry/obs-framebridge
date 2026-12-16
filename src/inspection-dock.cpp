#include "inspection-dock.hpp"
#include "frame-capture.hpp"
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QPainter>
#include <QMouseEvent>
#include <QPointer>
#include <QClipboard>
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalBlocker>
#include <QElapsedTimer>
#include <algorithm>
#include <functional>

namespace {
constexpr const char *dock_id="framebridge.inspector";
constexpr const char *settings_key="framebridge_inspector_v1";

class Canvas final : public QWidget {
public:
    explicit Canvas(QWidget *parent=nullptr):QWidget(parent){
        setMinimumHeight(100);setMouseTracking(true);
        setObjectName("framebridge.canvas");
    }
    PixelSnapshots::Readable frame;
    QRect region;
    std::function<void(QString)> readout;
    std::function<void(QRect)> selected;
    bool frozen=false;
    void refresh(PixelSnapshots::Readable next){
        if(!next || !frame || frame->width!=next->width || frame->height!=next->height){
            region={};dragging=false;frozen=false;
            if(selected)selected({});
        }
        if(!frozen)frame=std::move(next);
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.fillRect(rect(),palette().color(QPalette::Base));
        if(!frame){p.setPen(palette().color(QPalette::Text));p.drawText(rect(),Qt::AlignCenter,"Waiting for a frame");return;}
        QImage image(frame->pixels.data(),int(frame->width),int(frame->height),QImage::Format_RGBA8888);
        const auto area=imageRect();
        p.drawImage(area,image);
        if(region.isValid()){
            QRectF box(area.x()+region.x()*area.width()/frame->width,
                       area.y()+region.y()*area.height()/frame->height,
                       region.width()*area.width()/frame->width,
                       region.height()*area.height()/frame->height);
            p.setPen(QPen(Qt::black,3));p.drawRect(box);
            p.setPen(QPen(QColor("#38bdf8"),1));p.drawRect(box);
        }
    }
    void mousePressEvent(QMouseEvent *e) override{
        if(e->button()!=Qt::LeftButton || !frame || !imageRect().contains(e->position()))return;
        dragging=true;start=pixel(e->position());region=QRect(start,start);
        update();
    }
    void mouseMoveEvent(QMouseEvent *e) override{
        if(!frame)return;
        if(!dragging && !imageRect().contains(e->position()))return;
        const auto q=pixel(e->position());
        const auto *c=frame->pixels.data()+(size_t(q.y())*frame->width+q.x())*4;
        if(readout)readout(QString("X %1 · Y %2    RGB %3 %4 %5 · Luma %6")
            .arg(q.x()).arg(q.y()).arg(c[0]).arg(c[1]).arg(c[2]).arg(.299*c[0]+.587*c[1]+.114*c[2],0,'f',1));
        if(dragging){region=QRect(start,q).normalized();update();}
    }
    void mouseReleaseEvent(QMouseEvent *e) override{
        if(e->button()!=Qt::LeftButton || !dragging || !frame)return;
        dragging=false;region=QRect(start,pixel(e->position())).normalized();
        if(selected)selected(region);
        update();
    }
    void hideEvent(QHideEvent *e) override{
        // Hidden docks must not pin one of the three capture slots.
        frame.reset();region={};dragging=false;frozen=false;
        if(selected)selected({});
        QWidget::hideEvent(e);
    }
private:
    bool dragging=false;
    QPoint start;
    QRectF imageRect()const{
        if(!frame)return {};
        QSizeF fit(frame->width,frame->height);fit.scale(size(),Qt::KeepAspectRatio);
        return QRectF((width()-fit.width())/2,(height()-fit.height())/2,fit.width(),fit.height());
    }
    QPoint pixel(QPointF p)const{
        auto a=imageRect();
        if(a.width()<=0 || a.height()<=0 || !frame || frame->width==0 || frame->height==0)
            return {0,0};
        return {std::clamp(int((p.x()-a.x())*frame->width/a.width()),0,int(frame->width)-1),
                std::clamp(int((p.y()-a.y())*frame->height/a.height()),0,int(frame->height)-1)};
    }
};

class Inspector final : public QWidget {
public:
    explicit Inspector(FrameCapture *capture):capture_(capture){
        setObjectName("framebridge.inspector.widget");
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(8,8,8,8);layout->setSpacing(6);
        auto *title=new QLabel("Capture source");
        layout->addWidget(title);
        auto *row=new QHBoxLayout;
        source_=new QComboBox;source_->setObjectName("framebridge.source");
        source_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        source_->setMinimumContentsLength(10);
        auto *refresh=new QPushButton("Refresh");row->addWidget(source_,1);row->addWidget(refresh);
        layout->addLayout(row);
        auto *sizeRow=new QHBoxLayout;
        width_=number("framebridge.width",1,3840,640);
        height_=number("framebridge.height",1,2160,360);
        rate_=number("framebridge.rate",0,60,10);rate_->setSpecialValueText("Every tick");rate_->setSuffix(" Hz");
        sizeRow->addWidget(width_);sizeRow->addWidget(new QLabel("×"));sizeRow->addWidget(height_);sizeRow->addWidget(rate_);
        layout->addLayout(sizeRow);
        auto *actions=new QHBoxLayout;
        enabled_=new QCheckBox("Enabled");enabled_->setChecked(true);
        apply_=new QPushButton("Apply");apply_->setObjectName("framebridge.apply");
        actions->addWidget(enabled_);actions->addStretch();actions->addWidget(apply_);layout->addLayout(actions);
        status_=new QLabel;status_->setObjectName("framebridge.status");status_->setWordWrap(true);status_->setTextFormat(Qt::PlainText);
        layout->addWidget(status_);
        canvas_=new Canvas;layout->addWidget(canvas_,1);
        cursor_=new QLabel("Hover to inspect pixels");cursor_->setWordWrap(true);layout->addWidget(cursor_);
        auto *roiRow=new QHBoxLayout;
        roi_=new QLabel("Drag to select a region");roi_->setObjectName("framebridge.region");
        copy_=new QPushButton("Copy ROI");copy_->setEnabled(false);
        freeze_=new QPushButton("Freeze");freeze_->setCheckable(true);
        roiRow->addWidget(roi_,1);roiRow->addWidget(copy_);roiRow->addWidget(freeze_);
        layout->addLayout(roiRow);
        canvas_->readout=[this](QString s){cursor_->setText(s);};
        canvas_->selected=[this](QRect r){
            roi_->setText(r.isValid()?QString("%1, %2 · %3 × %4").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height()):"Drag to select a region");
            copy_->setEnabled(r.isValid());
        };
        connect(copy_,&QPushButton::clicked,this,[this]{
            const auto r=canvas_->region;
            if(r.isValid())QApplication::clipboard()->setText(QString("{ x=%1, y=%2, w=%3, h=%4 }").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height()));
        });
        connect(freeze_,&QPushButton::toggled,this,[this](bool on){canvas_->frozen=on&&bool(canvas_->frame);});
        connect(refresh,&QPushButton::clicked,this,[this]{populate(source_->currentData().toString());});
        connect(apply_,&QPushButton::clicked,this,[this]{
            if(!ready_ || !invalid_.isEmpty())return;
            const auto id=source_->currentData().toString();
            if(!capture_->configure_uuid(id.toStdString(),width_->value(),height_->value(),enabled_->isChecked(),rate_->value()))return;
            saved_=QJsonObject{{"version",1},{"uuid",id},{"width",width_->value()},{"height",height_->value()},{"enabled",enabled_->isChecked()},{"hz",rate_->value()}};
            canvas_->frozen=false;freeze_->setChecked(false);canvas_->refresh({});
            obs_frontend_save();
        });
        auto *timer=new QTimer(this);
        timer->setInterval(100);connect(timer,&QTimer::timeout,this,[this]{if(isVisible())updatePreview();});timer->start();
        elapsed_.start();
        populate({});
        setEnabled(false);
    }
    void ready(){
        ready_=true;setEnabled(invalid_.isEmpty());
        populate(saved_.value("uuid").toString());
        if(!invalid_.isEmpty())status_->setText("Unsupported saved inspector settings retained");
    }
    void changing(){
        ready_=false;setEnabled(false);canvas_->refresh({});freeze_->setChecked(false);
    }
    void cleanup(){
        changing();saved_={};invalid_.clear();
        capture_->configure_uuid("",1920,1080,true,0);
        fields();
    }
    void save(obs_data_t *data,bool saving){
        if(saving){
            if(data && (!saved_.isEmpty() || !invalid_.isEmpty())){
                const auto raw=invalid_.isEmpty()?QJsonDocument(saved_).toJson(QJsonDocument::Compact):invalid_;
                obs_data_set_string(data,settings_key,raw.constData());
            }
            return;
        }
        cleanup();
        const QByteArray raw=data?obs_data_get_string(data,settings_key):"";
        if(raw.isEmpty())return;
        const auto obj=QJsonDocument::fromJson(raw).object();
        auto integer=[&](const char *key,int low,int high){
            const auto v=obj.value(key);const int i=v.toInt(-1);
            return v.isDouble() && v.toDouble()==i && i>=low && i<=high;
        };
        if(obj.size()!=6 || obj.value("version")!=1 || !obj.value("uuid").isString() ||
           !obj.value("enabled").isBool() || !integer("width",1,3840) ||
           !integer("height",1,2160) || !integer("hz",0,60)){
            invalid_=raw;return;
        }
        saved_=obj;fields();
        capture_->configure_uuid(obj.value("uuid").toString().toStdString(),width_->value(),height_->value(),enabled_->isChecked(),rate_->value());
    }
private:
    FrameCapture *capture_;
    QComboBox *source_;
    QSpinBox *width_,*height_,*rate_;
    QCheckBox *enabled_;
    QPushButton *apply_,*copy_,*freeze_;
    QLabel *status_,*cursor_,*roi_;
    Canvas *canvas_;
    bool ready_=false;
    QJsonObject saved_;
    QByteArray invalid_;
    QElapsedTimer elapsed_;
    uint64_t lastBytes_=0,previewEpoch_=0;
    double bytesPerSecond_=0;
    QSpinBox *number(const char *id,int low,int high,int initial){
        auto *w=new QSpinBox;w->setObjectName(id);w->setRange(low,high);w->setValue(initial);return w;
    }
    void fields(){
        width_->setValue(saved_.value("width").toInt(640));
        height_->setValue(saved_.value("height").toInt(360));
        rate_->setValue(saved_.value("hz").toInt(10));
        enabled_->setChecked(saved_.value("enabled").toBool(true));
    }
    void populate(const QString &id){
        QSignalBlocker block(source_);
        source_->clear();source_->addItem("No capture",QString());
        auto add=[](QComboBox *box,obs_source_t *s){
            if(!s || obs_source_removed(s) || !(obs_source_get_output_flags(s)&OBS_SOURCE_VIDEO))return;
            QString uuid=QString::fromUtf8(obs_source_get_uuid(s));
            if(!uuid.isEmpty() && box->findData(uuid)<0)box->addItem(QString::fromUtf8(obs_source_get_name(s)),uuid);
        };
        obs_frontend_source_list scenes{};obs_frontend_get_scenes(&scenes);
        for(size_t i=0;i<scenes.sources.num;++i)add(source_,scenes.sources.array[i]);
        obs_frontend_source_list_free(&scenes);
        obs_enum_sources([](void *p,obs_source_t *s){auto *b=static_cast<QComboBox *>(p);
            if(s && !obs_source_removed(s) && (obs_source_get_output_flags(s)&OBS_SOURCE_VIDEO)){
                const auto u=QString::fromUtf8(obs_source_get_uuid(s));
                if(!u.isEmpty() && b->findData(u)<0)b->addItem(QString::fromUtf8(obs_source_get_name(s)),u);
            }return true;},source_);
        if(!id.isEmpty() && source_->findData(id)<0)source_->addItem("Missing source · select replacement",id);
        source_->setCurrentIndex(qMax(0,source_->findData(id)));
    }
    void updatePreview(){
        if(!ready_ || !invalid_.isEmpty())return;
        const auto epoch=capture_->identity_epoch();
        if(previewEpoch_!=epoch){canvas_->refresh({});previewEpoch_=epoch;}
        auto cfg=capture_->configuration();
        auto frame=capture_->snapshot();
        if(epoch!=capture_->identity_epoch())frame.reset();
        canvas_->refresh(frame);
        if(freeze_->isChecked()!=canvas_->frozen)freeze_->setChecked(canvas_->frozen);
        const auto bytes=capture_->transfer_bytes();
        if(elapsed_.elapsed()>=1000){bytesPerSecond_=double(bytes-lastBytes_)*1000/elapsed_.restart();lastBytes_=bytes;}
        obs_source_t *source=!cfg.uuid.empty()?obs_get_source_by_uuid(cfg.uuid.c_str()):
            !cfg.name.empty()?obs_get_source_by_name(cfg.name.c_str()):nullptr;
        const QString name=source?QString::fromUtf8(obs_source_get_name(source)):QString();
        if(source)obs_source_release(source);
        const QString state=!cfg.enabled?"Disabled":cfg.uuid.empty()&&cfg.name.empty()?"No capture":
            name.isEmpty()?"Source missing":frame?"Ready":"Waiting for frame";
        status_->setText(QString("%1 · %2 · %3 × %4 · %5\n%6 MiB/s mapped · %7 published · %8 pool drops")
            .arg(state,name).arg(cfg.width).arg(cfg.height)
            .arg(cfg.hz?QString::number(cfg.hz)+" Hz":"Every tick")
            .arg(bytesPerSecond_/1048576,0,'f',2).arg(capture_->publications()).arg(capture_->dropped()));
    }
};
QPointer<Inspector> dock;
void save_callback(obs_data_t *data,bool saving,void *){if(dock)dock->save(data,saving);}
}

void inspection_dock_register(FrameCapture *capture){
    auto *widget=new Inspector(capture);
    if(!obs_frontend_add_dock_by_id(dock_id,"FrameBridge",widget)){delete widget;return;}
    dock=widget;obs_frontend_add_save_callback(save_callback,nullptr);
}
void inspection_dock_event(obs_frontend_event event){
    if(!dock)return;
    switch(event){
    case OBS_FRONTEND_EVENT_FINISHED_LOADING:
    case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED:dock->ready();break;
    case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING:dock->changing();break;
    case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP:dock->cleanup();break;
    case OBS_FRONTEND_EVENT_EXIT:dock->changing();break;
    default:break;
    }
}
void inspection_dock_unregister(){
    // Remove the save callback and dock unconditionally, including after
    // OBS_FRONTEND_EVENT_EXIT: leaving a callback registered across module
    // unload would call save_callback() on a deleted widget.
    obs_frontend_remove_save_callback(save_callback,nullptr);
    if(dock)obs_frontend_remove_dock(dock_id);
    dock=nullptr;
}
