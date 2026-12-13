#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QEventLoop>
#include <QTest>
#include <QTemporaryDir>
#include <QImage>
#include <util/bmem.h>

OBS_DECLARE_MODULE()
static bool exited=false;
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"FBPROBE %s=%d",name,ok);}
static bool until(const std::function<bool()> &fn,int ms=4000){
    for(int i=0;i<ms;i+=50){if(fn())return true;QTest::qWait(50);}return fn();
}
static bool pixel(){
    calldata_t d;calldata_init(&d);calldata_set_int(&d,"x",10);calldata_set_int(&d,"y",10);
    bool ok=proc_handler_call(obs_get_proc_handler(),"framebuffer_get_pixel",&d) &&
        calldata_int(&d,"r")>240 && calldata_int(&d,"g")<10 && calldata_int(&d,"b")<10;
    calldata_free(&d);return ok;
}
static bool masked(){
    QTemporaryDir dir;
    if(!dir.isValid())return false;
    QImage img(2,1,QImage::Format_RGBA8888);
    img.setPixelColor(0,0,QColor(255,0,0,255));
    img.setPixelColor(1,0,QColor(0,0,255,0));
    auto path=dir.filePath("mask.png");
    if(!img.save(path))return false;
    calldata_t d;calldata_init(&d);
    calldata_set_string(&d,"id","fixture");
    calldata_set_string(&d,"path",qPrintable(path));
    bool ok=proc_handler_call(obs_get_proc_handler(),"framebuffer_load_reference",&d)&&calldata_int(&d,"success")==1;
    calldata_clear(&d);calldata_set_string(&d,"ref_id","fixture");
    calldata_set_int(&d,"x",0);calldata_set_int(&d,"y",0);calldata_set_int(&d,"w",2);calldata_set_int(&d,"h",1);
    ok=ok&&proc_handler_call(obs_get_proc_handler(),"framebuffer_compare_region",&d)&&calldata_float(&d,"similarity")<1;
    ok=ok&&proc_handler_call(obs_get_proc_handler(),"framebuffer_compare_region_masked",&d)&&calldata_float(&d,"similarity")==1;
    calldata_clear(&d);calldata_set_string(&d,"id","fixture");
    proc_handler_call(obs_get_proc_handler(),"framebuffer_unload_reference",&d);
    calldata_free(&d);return ok;
}
static bool ready(){
    calldata_t d;calldata_init(&d);
    const bool ok=proc_handler_call(obs_get_proc_handler(),"framebuffer_is_ready",&d) && calldata_int(&d,"ready")==1;
    calldata_free(&d);return ok;
}
static QString collection(){
    char *p=obs_frontend_get_current_scene_collection();auto s=QString::fromUtf8(p);bfree(p);return s;
}
static void run(){
    auto *main=static_cast<QMainWindow *>(obs_frontend_get_main_window());
    auto *dock=main->findChild<QDockWidget *>("framebridge.inspector");
    check("dock_registered",dock!=nullptr);
    if(!dock){main->close();return;}
    dock->show();dock->resize(400,460);
    auto *combo=dock->findChild<QComboBox *>("framebridge.source");
    auto *w=dock->findChild<QSpinBox *>("framebridge.width"),*h=dock->findChild<QSpinBox *>("framebridge.height"),*hz=dock->findChild<QSpinBox *>("framebridge.rate");
    auto *apply=dock->findChild<QPushButton *>("framebridge.apply");
    auto *status=dock->findChild<QLabel *>("framebridge.status"),*roi=dock->findChild<QLabel *>("framebridge.region");
    auto *canvas=dock->findChild<QWidget *>("framebridge.canvas");
    check("widgets",combo&&w&&h&&hz&&apply&&status&&roi&&canvas);
    if(!combo||!w||!h||!hz||!apply||!status||!roi||!canvas){main->close();return;}
    if(!qEnvironmentVariableIsSet("FB_RESTART")){
        check("initial_idle",!ready());
        auto *scene=obs_frontend_get_current_scene();
        auto *settings=obs_data_create();
        obs_data_set_int(settings,"color",0xff0000ff);
        obs_data_set_int(settings,"width",128);obs_data_set_int(settings,"height",72);
        auto *source=obs_source_create("color_source_v3","Inspector red",settings,nullptr);
        obs_data_release(settings);
        check("fixture",scene&&source);
        if(scene&&source){
            obs_scene_add(obs_scene_from_source(scene),source);
            for(auto *b:dock->findChildren<QPushButton *>())if(b->text()=="Refresh")b->click();
            auto uuid=QString::fromUtf8(obs_source_get_uuid(source));
            check("source_list",combo->findData(uuid)>0);
            combo->setCurrentIndex(combo->findData(uuid));w->setValue(128);h->setValue(72);hz->setValue(10);apply->click();
            check("actual_pixels",until([]{return ready()&&pixel();}));
            check("masked_reference",masked());
            check("live_status",until([&]{return status->text().contains("Ready")&&status->text().contains("10 Hz");}));
            QTest::mousePress(canvas,Qt::LeftButton,Qt::NoModifier,canvas->rect().center()-QPoint(12,8));
            QTest::mouseMove(canvas,canvas->rect().center()+QPoint(12,8));
            QTest::mouseRelease(canvas,Qt::LeftButton,Qt::NoModifier,canvas->rect().center()+QPoint(12,8));
            check("roi_selection",roi->text().contains("×"));
            obs_source_set_name(source,"Inspector renamed");
            check("rename_uuid",until([&]{return status->text().contains("Inspector renamed")&&pixel();}));
            const auto first=collection();
            obs_source_release(source);source=nullptr;
            obs_source_release(scene);scene=nullptr;
            obs_frontend_save();QTest::qWait(400);
            check("new_collection",obs_frontend_add_scene_collection("FrameBridge empty"));
            dock->show();QTest::qWait(400);
            check("collection_empty",until([&]{return !ready()&&status->text().contains("No capture");}));
            obs_frontend_set_current_scene_collection(qPrintable(first));
            dock->show();QTest::qWait(400);
            check("collection_restored",until([&]{return ready()&&pixel()&&combo->currentData().toString()==uuid;}));
        }
        if(source)obs_source_release(source);
        if(scene)obs_source_release(scene);
    }else{
        check("restart_pixels",until([]{return ready()&&pixel();}));
        check("restart_settings",w->value()==128&&h->value()==72&&hz->value()==10&&combo->currentText()=="Inspector renamed");
    }
    obs_frontend_save();QTest::qWait(500);main->close();
}
static void event(obs_frontend_event e,void*){
    if(e==OBS_FRONTEND_EVENT_EXIT)exited=true;
    if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1800,qApp,run);
}
bool obs_module_load(){qRegisterMetaType<std::string>("std::string");obs_frontend_add_event_callback(event,nullptr);return true;}
void obs_module_unload(){if(!exited)obs_frontend_remove_event_callback(event,nullptr);}
