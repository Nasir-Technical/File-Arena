#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QFileSystemModel>
#include <QDesktopServices>
#include <QUrl>
#include <QMenu>
#include <QAction>
#include <QFile>
#include <QInputDialog>
#include <QFileInfo>
#include <cstdlib>
#include <QProcess>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    qApp->setStyleSheet(R"(
    QWidget {
        background-color: #1e1e1e;
        color: #ffffff;
        font-size: 14px;
    }

    QTreeView, QListView {
        background-color: #2d2d2d;
        border: none;
    }

    QLineEdit {
        background-color: #3c3c3c;
        border: 1px solid #555;
        padding: 5px;
        color: white;
    }

    QMenu {
        background-color: #2d2d2d;
        color: white;
    }

    QMenu::item:selected {
        background-color: #0078d7;
    }

    QToolBar {
        background-color: #2d2d2d;
        border: none;
    }

    QToolButton {
        padding: 6px;
    }

    QToolButton:hover {
        background-color: #444;
    }
)");

    ui->listView->setContextMenuPolicy(Qt::CustomContextMenu);

    // File system model
    QFileSystemModel *model = new QFileSystemModel(this);
    model->setRootPath("");

    // Left side: Folders
    ui->treeView->setModel(model);
    ui->treeView->setRootIndex(model->index("C:/"));

    // Right Side: Files
    ui->listView->setModel(model);
    ui->listView->setRootIndex(model->index("C:/"));

    // Click pe Folder Open
    connect(ui->treeView, &QTreeView::clicked, this, [=](const QModelIndex &index){
        ui->listView->setRootIndex(index);
    });

    // Double click pe file open
    connect(ui->listView, &QListView::doubleClicked, this, [=](const QModelIndex &index){
        QString filePath = model->filePath(index);
        QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
    });

    // Right Click Logic File Delete & Rename
    connect(ui->listView, &QListView::customContextMenuRequested, this, [=](const QPoint &pos){
        QModelIndex index = ui->listView->indexAt(pos);

        QString filePath;

        if(index.isValid()){
            filePath = model->filePath(index);  // file pe click
        }else{
            filePath = model->filePath(ui->listView->rootIndex()); // empty area → current folder
        }

        QMenu menu;

        QAction *deleteAction = nullptr;
        QAction *renameAction = nullptr;
        QAction *extractAction = nullptr;
        QAction *zipAction = nullptr;

        if(index.isValid()){
            deleteAction = menu.addAction("Delete");
            renameAction = menu.addAction("Rename");
            extractAction = menu.addAction("Extract Here");
            zipAction = menu.addAction("Create ZIP");
        }

        // Always show
        QAction *copyAction = menu.addAction("Copy");
        QAction *pasteAction = menu.addAction("Paste");
        QAction *newFileAction = menu.addAction("New File");
        QAction *newFolderAction = menu.addAction("New Folder");

        QAction *seletedAction = menu.exec(ui->listView->viewport()->mapToGlobal(pos));

        // New File Create Logic
        if(seletedAction == newFileAction){
            bool ok;
            QString fileName = QInputDialog::getText(this, "New File", "Enter File Name:", QLineEdit::Normal, "", &ok);

            if(ok && !fileName.isEmpty()){

                QString path = model->filePath(ui->listView->rootIndex()) + "/" + fileName;
                QFile file(path);
                file.open(QIODevice::WriteOnly); // Create File
                file.close();
            }
        }

        // New Folder Create Logic
        if(seletedAction == newFolderAction){

            bool ok;
            QString folderName = QInputDialog::getText(this, "New Folder", "Enter Folder Name:", QLineEdit::Normal, "", &ok);

            if(ok && !folderName.isEmpty()){

                QString path = model->filePath(ui->listView->rootIndex()) + "/" + folderName;

                QDir().mkdir(path);
            }
        }

        // Delete Logic
        if(seletedAction == deleteAction){
            QFileInfo info(filePath);

            if(info.isDir()){
                QDir dir(filePath);
                dir.removeRecursively(); // folder delete
            }else{
                QFile::remove(filePath);
            }
        };

        // Rename Logic
        if(seletedAction == renameAction){
            bool ok;
            QString newName = QInputDialog::getText(this, "Rename", "Enter new name:", QLineEdit::Normal, "", &ok);

            if(ok && !newName.isEmpty()){
                QFile file(filePath);
                QString newPath = QFileInfo(filePath).dir().absoluteFilePath(newName);
                file.rename(newPath);
            }
        }

        // Extract Logic
        if(seletedAction == extractAction){

            if(!filePath.endsWith(".zip")) return;

            QString destPath = QFileInfo(filePath).absolutePath();

            QString command = "powershell -NoProfile -ExecutionPolicy Bypass -Command \"Expand-Archive -LiteralPath \\\""
                              + filePath + "\\\" -DestinationPath \\\""
                              + destPath + "\\\" -Force\"";

            system(command.toStdString().c_str());
        }

        // Create Zip Logic
        if(seletedAction == zipAction){

            QFileInfo info(filePath);

            QString zipPath = filePath + ".zip";

            // QString command;

            // Folder Zip Logic
            if(info.isDir()){
                // Folder ke liye
                QStringList args;
                args << "-NoProfile"
                     << "-ExecutionPolicy" << "Bypass"
                     << "-Command"
                     << "Compress-Archive -Path '" + filePath + "\\*' -DestinationPath '" + zipPath + "' -Force";

                QProcess::execute("powershell", args);
            }else{ // File Zip Logic
                QStringList args;
                args << "-NoProfile"
                     << "-ExecutionPolicy" << "Bypass"
                     << "-Command"
                     << "Compress-Archive -LiteralPath '" + filePath + "' -DestinationPath '" + zipPath + "' -Force";

                QProcess::execute("powershell", args);
            }

        }

       // Copy Logic
        if(seletedAction == copyAction){
            copiedPath = filePath;
        }

        // Paste Logic
        if(seletedAction == pasteAction){

            if(copiedPath.isEmpty()) return;

            QFileInfo info(copiedPath);

            QString destDir = model->filePath(ui->listView->rootIndex());
            QString newPath = destDir + "/" + info.fileName();

            if(info.isDir()){
                QDir dir;
                dir.mkpath(newPath);

                QDir sourceDir(copiedPath);
                foreach(QString file, sourceDir.entryList(QDir::Files)){
                    QFile::copy(copiedPath + "/" + file, newPath + "/" + file);
                }
            }else{
                QFile::copy(copiedPath, newPath);
            }
        }
    });

    // AdressBar
    ui->pathLineEdit->setText("C:/");

    connect(ui->pathLineEdit, &QLineEdit::returnPressed, this, [=](){

        QString path = ui->pathLineEdit->text();

        QModelIndex index = model->index(path);

        if(index.isValid()){
            ui->treeView->setRootIndex(index);
            ui->listView->setRootIndex(index);
        }
    });

    // Refresh Button
    connect(ui->actionRefresh, &QAction::triggered, this, [=](){
        ui->listView->setRootIndex(ui->listView->rootIndex());
    });

    // Back Button
    connect(ui->actionBack, &QAction::triggered, this, [=](){

        QModelIndex currentIndex = ui->listView->rootIndex();
        QModelIndex parentIndex = currentIndex.parent();

        if(parentIndex.isValid()){
            ui->listView->setRootIndex(parentIndex);
            ui->treeView->setRootIndex(parentIndex);
        }
    });
};


MainWindow::~MainWindow()
{
    delete ui;
}
