#include "InfoWindow.h"
#include "PermissionsView.h"
#include "model/FileInfo.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QLabel>
#include <QFormLayout>
#include <QLocale>

InfoWindow::InfoWindow(const QString &path, QWidget *parent)
    : QDialog(parent), m_path(path)
{
    FileInfo fi(path);
    setWindowTitle(fi.name() + " Info");
    setMinimumSize(350, 400);

    auto *layout = new QVBoxLayout(this);

    // Header: icon + name
    auto *header = new QHBoxLayout;
    m_iconLabel = new QLabel;
    m_iconLabel->setPixmap(fi.icon(64).pixmap(64, 64));
    header->addWidget(m_iconLabel);
    m_nameLabel = new QLabel("<b>" + fi.name() + "</b>");
    m_nameLabel->setTextFormat(Qt::RichText);
    header->addWidget(m_nameLabel, 1);
    layout->addLayout(header);

    // Tabs
    auto *tabs = new QTabWidget;

    auto *generalTab = new QWidget;
    setupGeneralTab(generalTab, path);
    tabs->addTab(generalTab, "General");

    auto *permTab = new QWidget;
    setupPermissionsTab(permTab, path);
    tabs->addTab(permTab, "Permissions");

    layout->addWidget(tabs);
}

void InfoWindow::setupGeneralTab(QWidget *tab, const QString &path)
{
    FileInfo fi(path);
    auto *form = new QFormLayout(tab);

    form->addRow("Kind:", new QLabel(fi.kindDescription()));
    form->addRow("MIME Type:", new QLabel(fi.mimeTypeName()));
    form->addRow("Path:", new QLabel(fi.parentPath()));

    if (!fi.isDirectory()) {
        QLocale locale;
        form->addRow("Size:", new QLabel(locale.formattedDataSize(fi.size())));
    }

    form->addRow("Modified:", new QLabel(QLocale().toString(fi.modified(), QLocale::LongFormat)));
    form->addRow("Created:", new QLabel(QLocale().toString(fi.created(), QLocale::LongFormat)));

    if (fi.isSymLink()) {
        form->addRow("Link Target:", new QLabel(fi.qFileInfo().symLinkTarget()));
    }
}

void InfoWindow::setupPermissionsTab(QWidget *tab, const QString &path)
{
    auto *layout = new QVBoxLayout(tab);
    auto *permsView = new PermissionsView(path, tab);
    layout->addWidget(permsView);
    layout->addStretch();
}
