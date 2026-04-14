#include "mainwindow.h"

#include <QMimeData>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QClipboard>
#include <QCloseEvent>
#include <QSignalBlocker>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    editor = new QPlainTextEdit(this);
    setCentralWidget(editor);

    createActions();
    createMenus();
    createToolBar();

    statusBar()->showMessage("Ready");

    connect(editor, &QPlainTextEdit::textChanged, this, [this]() {
        modified = true;
    });

    connect(editor, &QPlainTextEdit::copyAvailable,
            cutAct, &QAction::setEnabled);

    connect(editor, &QPlainTextEdit::copyAvailable,
            copyAct, &QAction::setEnabled);

    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, [this]() {
        pasteAct->setEnabled(QApplication::clipboard()->mimeData()->hasText());
    });

    cutAct->setEnabled(false);
    copyAct->setEnabled(false);
    pasteAct->setEnabled(false);

    setWindowTitle("Untitled - QuickPad");
    resize(800, 600);
    editor->setFocus();
}

void MainWindow::createActions()
{
    newAct = new QAction("New", this);
    newAct->setShortcut(QKeySequence::New);

    openAct = new QAction("Open", this);
    openAct->setShortcut(QKeySequence::Open);

    saveAct = new QAction("Save", this);
    saveAct->setShortcut(QKeySequence::Save);

    saveAsAct = new QAction("Save As", this);
    saveAsAct->setShortcut(QKeySequence::SaveAs);

    exitAct = new QAction("Exit", this);
    exitAct->setShortcut(QKeySequence::Quit);

    cutAct = new QAction("Cut", this);
    cutAct->setShortcut(QKeySequence::Cut);

    copyAct = new QAction("Copy", this);
    copyAct->setShortcut(QKeySequence::Copy);

    pasteAct = new QAction("Paste", this);
    pasteAct->setShortcut(QKeySequence::Paste);

    selectAllAct = new QAction("Select All", this);
    selectAllAct->setShortcut(QKeySequence::SelectAll);

    connect(newAct, &QAction::triggered, this, &MainWindow::newFile);
    connect(openAct, &QAction::triggered, this, &MainWindow::openFile);
    connect(saveAct, &QAction::triggered, this, &MainWindow::saveFile);
    connect(saveAsAct, &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(exitAct, &QAction::triggered, this, &QWidget::close);

    connect(cutAct, &QAction::triggered, editor, &QPlainTextEdit::cut);
    connect(copyAct, &QAction::triggered, editor, &QPlainTextEdit::copy);
    connect(pasteAct, &QAction::triggered, editor, &QPlainTextEdit::paste);
    connect(selectAllAct, &QAction::triggered, editor, &QPlainTextEdit::selectAll);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu("File");
    fileMenu->addAction(newAct);
    fileMenu->addAction(openAct);
    fileMenu->addAction(saveAct);
    fileMenu->addAction(saveAsAct);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);

    QMenu *editMenu = menuBar()->addMenu("Edit");
    editMenu->addAction(cutAct);
    editMenu->addAction(copyAct);
    editMenu->addAction(pasteAct);
    editMenu->addAction(selectAllAct);
}

void MainWindow::createToolBar()
{
    QToolBar *toolBar = addToolBar("Main");
    toolBar->addAction(newAct);
    toolBar->addAction(openAct);
    toolBar->addAction(saveAct);
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;

    editor->clear();
    currentFilePath.clear();
    modified = false;

    setWindowTitle("Untitled - QuickPad");
    statusBar()->showMessage("New file created", 2000);

    editor->setFocus();
}

void MainWindow::openFile()
{
    if (!maybeSave())
        return;

    QString fileName = QFileDialog::getOpenFileName(this, "Open File");

    if (fileName.isEmpty())
        return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", file.errorString());
        return;
    }

    QTextStream in(&file);

    QSignalBlocker blocker(editor);
    editor->setPlainText(in.readAll());

    currentFilePath = fileName;
    modified = false;

    setWindowTitle(currentFilePath + " - QuickPad");
    statusBar()->showMessage("File opened", 2000);

    editor->setFocus();
}

bool MainWindow::saveFile()
{
    if (currentFilePath.isEmpty())
        return saveFileAs();

    QFile file(currentFilePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", file.errorString());
        return false;
    }

    QTextStream out(&file);
    out << editor->toPlainText();

    modified = false;
    setWindowTitle(currentFilePath + " - QuickPad");
    statusBar()->showMessage("File saved", 2000);

    return true;
}

bool MainWindow::saveFileAs()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Save File");

    if (fileName.isEmpty())
        return false;

    currentFilePath = fileName;
    return saveFile();
}

bool MainWindow::maybeSave()
{
    if (!modified)
        return true;

    QMessageBox::StandardButton ret;
    ret = QMessageBox::warning(this,
                               "QuickPad",
                               "The document has been modified.\nSave changes?",
                               QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

    if (ret == QMessageBox::Save)
        return saveFile();
    else if (ret == QMessageBox::Cancel)
        return false;

    return true;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
