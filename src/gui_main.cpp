#include "copier.hpp"
#include "drive_enumerator.hpp"

#include <QApplication>
#include <QComboBox>
#include <QFileDialog>
#include <QFutureWatcher>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <filesystem>

namespace {
constexpr auto kStyle = R"(
QWidget { background:#080d0c; color:#d5e5dc; font-family:'Consolas','Menlo',monospace; font-size:13px; }
QMainWindow { background:#080d0c; }
QFrame#panel { background:#0d1512; border:1px solid #1d382b; border-radius:9px; }
QLabel#brand { color:#7cff9b; font-size:25px; font-weight:800; letter-spacing:2px; }
QLabel#sub { color:#688a78; font-size:10px; letter-spacing:3px; }
QLabel#section { color:#75f69a; font-weight:700; letter-spacing:1px; }
QLabel#muted { color:#779084; }
QLabel#value { color:#d8f6e2; }
QPushButton { background:#10251a; color:#8cffaa; border:1px solid #2c6844; border-radius:5px; padding:9px 14px; font-weight:700; }
QPushButton:hover { background:#173925; border-color:#70f69a; }
QPushButton:disabled { color:#52645a; border-color:#26352c; background:#101713; }
QPushButton#primary { background:#79f59a; color:#061109; border:0; font-size:14px; padding:13px; }
QPushButton#primary:hover { background:#a0ffb7; }
QLineEdit, QComboBox { background:#070c0a; color:#c8f5d6; border:1px solid #254a34; border-radius:4px; padding:9px; }
QComboBox QAbstractItemView { background:#0d1512; selection-background-color:#1d5633; }
QRadioButton { spacing:8px; color:#c5d9cc; }
QRadioButton::indicator { width:13px; height:13px; border:1px solid #4d8761; border-radius:7px; background:#080d0c; }
QRadioButton::indicator:checked { background:#79f59a; border:3px solid #173b25; }
QProgressBar { background:#050907; border:1px solid #244832; border-radius:4px; height:11px; text-align:center; }
QProgressBar::chunk { background:#66e98b; border-radius:3px; }
QStatusBar { color:#6f9c7e; border-top:1px solid #1b3325; }
)";

QFrame* panel(QWidget* parent = nullptr) {
    auto* f = new QFrame(parent);
    f->setObjectName("panel");
    return f;
}

class MainWindow final : public QMainWindow {
public:
    MainWindow() {
        setWindowTitle("BLUE//RAY COPIER — optical media utility");
        resize(900, 690);
        setMinimumSize(760, 600);
        setStyleSheet(QString::fromUtf8(kStyle));

        auto* root = new QWidget;
        auto* outer = new QVBoxLayout(root);
        outer->setContentsMargins(28, 22, 28, 18);
        outer->setSpacing(15);

        auto* header = new QHBoxLayout;
        auto* brandBox = new QVBoxLayout;
        auto* brand = new QLabel("BLUE//RAY"); brand->setObjectName("brand");
        auto* subtitle = new QLabel("OPTICAL MEDIA IMAGING SYSTEM  //  BUILD 0.2.0"); subtitle->setObjectName("sub");
        brandBox->addWidget(brand); brandBox->addWidget(subtitle);
        header->addLayout(brandBox); header->addStretch();
        auto* online = new QLabel("●  LOCAL MODE"); online->setStyleSheet("color:#79f59a; font-weight:700; padding:8px; border:1px solid #28583a; border-radius:4px;");
        header->addWidget(online, 0, Qt::AlignTop);
        outer->addLayout(header);

        auto* drivePanel = panel();
        auto* driveLayout = new QVBoxLayout(drivePanel);
        driveLayout->setContentsMargins(18,15,18,16);
        auto* driveTitle = new QLabel("01  /  SOURCE DEVICE"); driveTitle->setObjectName("section");
        driveLayout->addWidget(driveTitle);
        auto* driveRow = new QHBoxLayout;
        drive_ = new QComboBox;
        drive_->setMinimumHeight(40);
        auto* refresh = new QPushButton("RESCAN");
        driveRow->addWidget(drive_,1); driveRow->addWidget(refresh);
        driveLayout->addLayout(driveRow);
        auto* sourceHint = new QLabel("Select a mounted disc folder for file-level operations. Raw-sector imaging requires a supported MMC backend.");
        sourceHint->setObjectName("muted"); sourceHint->setWordWrap(true);
        driveLayout->addWidget(sourceHint);
        outer->addWidget(drivePanel);

        auto* paths = panel();
        auto* pathsLayout = new QGridLayout(paths);
        pathsLayout->setContentsMargins(18,15,18,16); pathsLayout->setHorizontalSpacing(10); pathsLayout->setVerticalSpacing(10);
        auto* pathsTitle = new QLabel("02  /  DATA PATHS"); pathsTitle->setObjectName("section");
        pathsLayout->addWidget(pathsTitle,0,0,1,3);
        pathsLayout->addWidget(new QLabel("SOURCE DIRECTORY"),1,0);
        source_ = new QLineEdit; source_->setPlaceholderText("Choose mounted Blu-ray folder…"); source_->setReadOnly(true);
        auto* sourceBrowse = new QPushButton("BROWSE");
        pathsLayout->addWidget(source_,1,1); pathsLayout->addWidget(sourceBrowse,1,2);
        pathsLayout->addWidget(new QLabel("DESTINATION"),2,0);
        destination_ = new QLineEdit; destination_->setPlaceholderText("Choose backup destination…"); destination_->setReadOnly(true);
        auto* destBrowse = new QPushButton("BROWSE");
        pathsLayout->addWidget(destination_,2,1); pathsLayout->addWidget(destBrowse,2,2);
        outer->addWidget(paths);

        auto* modePanel = panel();
        auto* modeLayout = new QVBoxLayout(modePanel); modeLayout->setContentsMargins(18,15,18,16);
        auto* modeTitle = new QLabel("03  /  OPERATION MODE"); modeTitle->setObjectName("section"); modeLayout->addWidget(modeTitle);
        auto* modes = new QHBoxLayout;
        copyMode_ = new QRadioButton("FILE COPY"); copyMode_->setChecked(true);
        verifyMode_ = new QRadioButton("VERIFY BACKUP");
        modes->addWidget(copyMode_); modes->addSpacing(25); modes->addWidget(verifyMode_); modes->addStretch();
        modeLayout->addLayout(modes);
        outer->addWidget(modePanel);

        auto* runPanel = panel();
        auto* runLayout = new QVBoxLayout(runPanel); runLayout->setContentsMargins(18,15,18,16); runLayout->setSpacing(11);
        auto* runTitle = new QLabel("04  /  EXECUTION CONSOLE"); runTitle->setObjectName("section"); runLayout->addWidget(runTitle);
        progress_ = new QProgressBar; progress_->setRange(0,100); progress_->setValue(0); progress_->setFormat("IDLE  //  WAITING FOR COMMAND");
        runLayout->addWidget(progress_);
        auto* buttons = new QHBoxLayout;
        status_ = new QLabel("READY  —  No operation running"); status_->setObjectName("muted");
        runButton_ = new QPushButton("▶  START OPERATION"); runButton_->setObjectName("primary"); runButton_->setMinimumWidth(210);
        buttons->addWidget(status_,1); buttons->addWidget(runButton_); runLayout->addLayout(buttons);
        outer->addWidget(runPanel);
        outer->addStretch();

        auto* footer = new QLabel("[SAFE MODE]  No encryption or copy-protection bypass  //  SHA-256 integrity checks");
        footer->setObjectName("muted"); outer->addWidget(footer);
        setCentralWidget(root);
        statusBar()->showMessage("SYSTEM READY  //  Cross-platform core  //  GUI preview build");

        connect(refresh,&QPushButton::clicked,this,[this]{ refreshDrives(); });
        connect(sourceBrowse,&QPushButton::clicked,this,[this]{ const auto p=QFileDialog::getExistingDirectory(this,"Select mounted disc folder"); if(!p.isEmpty()) source_->setText(p); });
        connect(destBrowse,&QPushButton::clicked,this,[this]{ const auto p=QFileDialog::getExistingDirectory(this,"Select backup destination"); if(!p.isEmpty()) destination_->setText(p); });
        connect(runButton_,&QPushButton::clicked,this,[this]{ startOperation(); });
        refreshDrives();
    }
private:
    void refreshDrives() {
        drive_->clear();
        const auto drives=bdc::enumerate_optical_drives();
        for(const auto& d:drives) drive_->addItem(QString::fromStdString(d.path+"  —  "+d.description));
        if(drives.empty()) drive_->addItem("No optical drive detected");
        statusBar()->showMessage(QString("DEVICE SCAN COMPLETE  //  %1 optical device(s) found").arg(drives.size()));
    }
    void startOperation() {
        const auto src=source_->text().trimmed();
        const auto dst=destination_->text().trimmed();
        if(src.isEmpty()||dst.isEmpty()) { QMessageBox::warning(this,"Missing paths","Select both a source directory and a destination directory."); return; }
        if(std::filesystem::path(src.toStdString())==std::filesystem::path(dst.toStdString())) { QMessageBox::warning(this,"Invalid destination","Source and destination must be different directories."); return; }
        runButton_->setEnabled(false); progress_->setRange(0,0); progress_->setFormat("PROCESSING  //  PLEASE WAIT");
        status_->setText(copyMode_->isChecked()?"COPY RUNNING…":"VERIFY RUNNING…");
        const bool doCopy=copyMode_->isChecked();
        auto* watcher=new QFutureWatcher<bdc::OperationResult>(this);
        connect(watcher,&QFutureWatcher<bdc::OperationResult>::finished,this,[this,watcher]{
            const auto result=watcher->result(); watcher->deleteLater();
            progress_->setRange(0,100); progress_->setValue(result.success?100:0);
            progress_->setFormat(result.success?"COMPLETE  //  INTEGRITY OPERATION FINISHED":"FAILED  //  CHECK LOG MESSAGE");
            status_->setText(QString::fromStdString(result.message)+QString("  |  %1 files  |  %2 bytes").arg(static_cast<qulonglong>(result.files)).arg(static_cast<qulonglong>(result.bytes)));
            runButton_->setEnabled(true);
            if(!result.success) QMessageBox::critical(this,"Operation failed",QString::fromStdString(result.message));
        });
        watcher->setFuture(QtConcurrent::run([doCopy,src,dst]{
            return doCopy ? bdc::copy_tree(src.toStdString(),dst.toStdString())
                          : bdc::verify_tree(src.toStdString(),dst.toStdString());
        }));
    }
    QComboBox* drive_{}; QLineEdit* source_{}; QLineEdit* destination_{};
    QRadioButton* copyMode_{}; QRadioButton* verifyMode_{};
    QProgressBar* progress_{}; QLabel* status_{}; QPushButton* runButton_{};
};
}

int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QApplication::setApplicationName("BlueRayCopier");
    MainWindow window; window.show();
    return app.exec();
}
