
#ifndef RESPONSIVEUI_H
#define RESPONSIVEUI_H

#include <QEvent>
#include <QFont>
#include <QHash>
#include <QObject>
#include <QPushButton>
#include <QTableView>
#include <QWidget>
#include <QHeaderView>
#include <QSizePolicy>
#include <QRegularExpression>
#include <QVector>
#include <QtGlobal>
#include <QtMath>

class ResponsiveUiScaler final : public QObject
{
    Q_OBJECT

public:
    explicit ResponsiveUiScaler(QWidget *window)
        : QObject(window),
        m_window(window),
        m_baseSize(window->size())
    {
        if (m_baseSize.width() <= 0 || m_baseSize.height() <= 0)
            m_baseSize = QSize(900, 600);

        captureWidgets();
        window->installEventFilter(this);
    }

    void refresh()
    {
        captureWidgets();
        applyScale();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_window && event->type() == QEvent::Resize) {
            captureWidgets();
            applyScale();
        }

        return QObject::eventFilter(watched, event);
    }

private:
    struct WidgetBase
    {
        QFont font;
        QString styleSheet;
        QString lastAppliedStyleSheet;

        int minimumHeight = 0;
        int buttonHeight = 0;
        int tableRowHeight = 0;

        bool isButton = false;
    };

    QWidget *m_window = nullptr;
    QSize m_baseSize;

    QHash<QWidget *, WidgetBase> m_widgets;

    void captureWidgets()
    {
        const auto children = m_window->findChildren<QWidget *>();

        for (QWidget *widget : children) {
            if (!widget || m_widgets.contains(widget))
                continue;

            WidgetBase base;

            base.font = widget->font();
            base.styleSheet = widget->styleSheet();
            base.lastAppliedStyleSheet = base.styleSheet;
            base.minimumHeight = widget->minimumHeight();

            base.isButton =
                qobject_cast<QPushButton *>(widget) != nullptr;

            if (base.isButton) {
                base.buttonHeight = qMax(
                    widget->minimumHeight(),
                    widget->sizeHint().height()
                    );

                QSizePolicy policy = widget->sizePolicy();
                policy.setVerticalPolicy(QSizePolicy::Expanding);
                widget->setSizePolicy(policy);
            }

            if (auto *table = qobject_cast<QTableView *>(widget)) {
                if (table->verticalHeader()) {
                    base.tableRowHeight =
                        table->verticalHeader()->defaultSectionSize();
                }
            }

            m_widgets.insert(widget, base);
        }
    }

    QString scaleStyleSheet(const QString &source, qreal scale)
    {
        QString result = source;

        static const QRegularExpression expression(
            R"(font-size\s*:\s*(\d+(?:\.\d+)?)px)",
            QRegularExpression::CaseInsensitiveOption
            );

        QVector<QPair<int, QString>> replacements;

        auto matches = expression.globalMatch(result);

        while (matches.hasNext()) {
            const auto match = matches.next();

            const qreal originalSize = match.captured(1).toDouble();
            const qreal newSize = qMax<qreal>(
                8.0,
                originalSize * scale
                );

            replacements.append({
                match.capturedStart(1),
                QString::number(newSize, 'f', 1)
            });
        }

        // Zmiana od końca, aby nie przesuwać pozycji kolejnych dopasowań.
        for (int i = replacements.size() - 1; i >= 0; --i) {
            const int position = replacements[i].first;

            const int length = expression
                                   .match(result, position)
                                   .capturedLength(1);

            result.replace(position, length, replacements[i].second);
        }

        return result;
    }

    void applyScale()
    {
        if (!m_window)
            return;

        const qreal widthScale =
            static_cast<qreal>(m_window->width()) /
            qMax(1, m_baseSize.width());

        const qreal heightScale =
            static_cast<qreal>(m_window->height()) /
            qMax(1, m_baseSize.height());

        // Skala uwzględnia jednocześnie szerokość i wysokość.
        const qreal scale = qBound<qreal>(
            0.75,
            qSqrt(widthScale * heightScale),
            1.60
            );

        for (auto it = m_widgets.begin(); it != m_widgets.end(); ++it) {
            QWidget *widget = it.key();

            if (!widget)
                continue;

            WidgetBase &base = it.value();

            // Obsługa zmian arkuszy stylów wprowadzanych w trakcie gry.
            if (widget->styleSheet() != base.lastAppliedStyleSheet) {
                base.styleSheet = widget->styleSheet();
            }

            // Skalowanie czcionek ustawionych w CSS.
            const QString scaledStyle = scaleStyleSheet(
                base.styleSheet,
                scale
                );

            if (widget->styleSheet() != scaledStyle)
                widget->setStyleSheet(scaledStyle);

            base.lastAppliedStyleSheet = scaledStyle;

            // Skalowanie czcionek ustawionych przez QFont.
            QFont scaledFont = base.font;

            if (base.font.pointSizeF() > 0.0) {
                scaledFont.setPointSizeF(
                    qMax<qreal>(1.0, base.font.pointSizeF() * scale)
                    );
            }
            else if (base.font.pixelSize() > 0) {
                scaledFont.setPixelSize(
                    qMax(1, qRound(base.font.pixelSize() * scale))
                    );
            }

            widget->setFont(scaledFont);

            // Skalowanie wysokości przycisków.
            if (base.isButton && base.buttonHeight > 0) {
                widget->setMinimumHeight(
                    qMax(1, qRound(base.buttonHeight * scale))
                    );
            }
            else if (base.minimumHeight > 0) {
                widget->setMinimumHeight(
                    qMax(1, qRound(base.minimumHeight * scale))
                    );
            }

            // Skalowanie wysokości wierszy tabel.
            if (auto *table = qobject_cast<QTableView *>(widget)) {
                if (table->verticalHeader() && base.tableRowHeight > 0) {
                    table->verticalHeader()->setDefaultSectionSize(
                        qMax(1, qRound(base.tableRowHeight * scale))
                        );
                }
            }
        }
    }
};

namespace ResponsiveUi
{
inline void install(QWidget *window)
{
    if (window && !window->findChild<ResponsiveUiScaler *>()) {
        new ResponsiveUiScaler(window);
    }
}

inline void refresh(QWidget *window)
{
    if (window) {
        if (auto *scaler = window->findChild<ResponsiveUiScaler *>()) {
            scaler->refresh();
        }
    }
}
}

#endif // RESPONSIVEUI_H
