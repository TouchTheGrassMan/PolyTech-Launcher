/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "PageDialog.h"

#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "settings/SettingsObject.h"

#include "ui/obsidium/ObsidiumDialog.h"
#include "ui/obsidium/ObsidiumFrame.h"
#include "ui/widgets/PageContainer.h"


PageDialog::PageDialog(BasePageProvider* pageProvider, QString defaultId, QWidget* parent) : QDialog(parent)
{
    // Obsidium: the launcher's own window — the painted frame, the pixel font, the purple and
    // bronze controls (ObsidiumStyle::settingsCss) for every page inside.
    new ObsidiumWindowChrome(this);
    setObjectName(QStringLiteral("obsidiumSettings"));
    setStyleSheet(ObsidiumStyle::settingsCss());
    setMinimumSize(760, 520);

    setWindowTitle(pageProvider->dialogTitle());
    m_container = new PageContainer(pageProvider, std::move(defaultId), this);
    tintLinks();
    if (auto* grid = qobject_cast<QGridLayout*>(m_container->layout())) {
        grid->setHorizontalSpacing(14);
        grid->setVerticalSpacing(8);
    }

    auto* mainLayout = new QVBoxLayout(this);

    auto* focusStealer = new QPushButton(this);
    mainLayout->addWidget(focusStealer);
    focusStealer->setDefault(true);
    focusStealer->hide();

    // the title row: the name in the pixel font and a close button, as in the other windows
    auto* titleRow = new QHBoxLayout();
    m_title = new QLabel(tr("Настройки"), this);
    m_title->setFont(Obsidium::pixelFont(18));
    m_title->setStyleSheet(QStringLiteral("QLabel { color: %1; font-size: 18px; }").arg(ObsidiumStyle::rgb(Obsidium::TEXT_COLOR)));
    titleRow->addWidget(m_title);
    titleRow->addStretch(1);
    auto* closeButton = new ObsidiumIconButton(ObsidiumIconButton::Icon::Close, this);
    closeButton->setToolTip(tr("Закрыть"));
    connect(closeButton, &QAbstractButton::clicked, this, &PageDialog::reject);
    titleRow->addWidget(closeButton);
    mainLayout->addLayout(titleRow);
    mainLayout->addSpacing(8);

    mainLayout->addWidget(m_container);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(18, 12, 18, 16);

    setLayout(mainLayout);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("&OK"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    buttons->button(QDialogButtonBox::Ok)->setObjectName(QStringLiteral("obsidiumOk"));
    for (auto* button : buttons->buttons()) {
        button->setIcon(QIcon());  // no stock icons: plain captions, as on the other windows
        button->setCursor(Qt::PointingHandCursor);
    }
    buttons->setContentsMargins(0, 8, 0, 0);
    m_container->addButtons(buttons);

    connect(buttons->button(QDialogButtonBox::Ok), &QPushButton::clicked, this, &PageDialog::accept);
    connect(buttons->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &PageDialog::reject);

    restoreGeometry(QByteArray::fromBase64(APPLICATION->settings()->get("PagedGeometry").toString().toUtf8()));
}

void PageDialog::accept()
{
    if (handleClose())
        QDialog::accept();
}

void PageDialog::closeEvent(QCloseEvent* event)
{
    if (handleClose())
        QDialog::closeEvent(event);
}

bool PageDialog::handleClose()
{
    qDebug() << "Paged dialog close requested";
    if (!m_container->prepareToClose())
        return false;

    qDebug() << "Paged dialog close approved";
    APPLICATION->settings()->set("PagedGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    qDebug() << "Paged dialog geometry saved";

    emit applied();
    return true;
}

void PageDialog::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        m_title->setText(tr("Настройки"));
        tintLinks();
    }
    QDialog::changeEvent(event);
}

void PageDialog::tintLinks()
{
    // Links in the pages' texts in the obsidian purple. A style sheet has no say over link
    // colors, and a styled window does not take them from a palette either: the color goes
    // into the links themselves.
    static const QString tinted = QStringLiteral("<a style=\"color: #dba7ff;\" ");
    for (auto* label : m_container->findChildren<QLabel*>()) {
        QString text = label->text();
        if (!text.contains(QLatin1String("<a ")))
            continue;
        text.replace(QLatin1String("<a "), tinted);
        // already tinted: the replace above doubled the style, undo that
        text.replace(tinted + QStringLiteral("style=\"color: #dba7ff;\" "), tinted);
        label->setText(text);
    }
}
