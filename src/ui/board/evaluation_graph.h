#pragma once

#include "engine/uci/uci_info.h"
#include <QColor>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>

namespace zelyrachess::ui {

struct EvaluationGraphSample {
    std::size_t nodeId = 0;
    int ply = 0;
    quint64 seriesId = 0;
    QString seriesName;
    QColor color;
    engine::WhitePerspectiveScore score;
    std::optional<engine::WdlScore> wdl;
};

class EvaluationGraph final : public QWidget {
public:
    using NodeSelectionHandler = std::function<void(std::size_t)>;

    explicit EvaluationGraph(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName(QStringLiteral("evaluationGraph"));
        setAccessibleName(QObject::tr("Evaluation graph"));
        setAccessibleDescription(QObject::tr("Shows engine evaluations from minus five to plus five pawns along the selected game line. Click a point to select its position."));
        setMinimumHeight(184);
        setMouseTracking(true);
    }

    void setSamples(std::vector<EvaluationGraphSample> samples, std::vector<std::size_t> selectedPath) {
        samples_ = std::move(samples);
        path_ = std::move(selectedPath);
        update();
    }
    void setNodeSelectionHandler(NodeSelectionHandler handler) { nodeSelectionHandler_ = std::move(handler); }
    [[nodiscard]] std::size_t sampleCount() const { return samples_.size(); }
    [[nodiscard]] std::optional<QPointF> pointForNodeId(std::size_t nodeId) const {
        const auto pathIt = std::find(path_.begin(), path_.end(), nodeId);
        if (pathIt == path_.end()) return std::nullopt;
        const int ply = static_cast<int>(std::distance(path_.begin(), pathIt));
        const int maxPly = path_.empty() ? 0 : static_cast<int>(path_.size() - 1);
        for (const auto& sample : samples_)
            if (sample.nodeId == nodeId && sample.ply == ply)
                return QPointF(plyToX(ply, maxPly, plotRect()), valueToY(scoreToGraphValue(sample.score), plotRect()));
        return std::nullopt;
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto textColor = palette().color(QPalette::Text);
        const auto mutedColor = textColor;
        const auto accentColor = palette().color(QPalette::Highlight);
        const bool dark = palette().color(QPalette::Window).lightness() < 128;
        const QRectF card = QRectF(rect()).adjusted(2, 2, -2, -2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette().color(QPalette::Base));
        painter.drawRoundedRect(card, 11, 11);
        const QRectF plot = plotRect();
        painter.setPen(QPen(palette().color(QPalette::Mid), 1));
        painter.setBrush(palette().color(QPalette::Base));
        painter.drawRoundedRect(plot, 6, 6);

        const double zeroY = valueToY(0.0, plot);
        QColor whiteAdvantage = accentColor;
        whiteAdvantage.setAlpha(dark ? 48 : 34);
        QColor blackAdvantage = dark ? QColor(QStringLiteral("#96a5bd")) : QColor(QStringLiteral("#536a83"));
        blackAdvantage.setAlpha(dark ? 38 : 28);
        painter.save();
        QPainterPath plotClip;
        plotClip.addRoundedRect(plot, 6, 6);
        painter.setClipPath(plotClip);
        painter.fillRect(QRectF(plot.left(), plot.top(), plot.width(), zeroY - plot.top()), whiteAdvantage);
        painter.fillRect(QRectF(plot.left(), zeroY, plot.width(), plot.bottom() - zeroY), blackAdvantage);

        for (int step = -2; step <= 2; ++step) {
            const double value = static_cast<double>(step) * 2.5;
            const double y = valueToY(value, plot);
            QColor gridColor = step == 0 ? textColor : palette().color(QPalette::Mid);
            gridColor.setAlpha(step == 0 ? 210 : (dark ? 66 : 82));
            painter.setPen(QPen(gridColor, step == 0 ? 1.8 : 1,
                                step == 0 ? Qt::SolidLine : Qt::DotLine,
                                Qt::RoundCap));
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        }
        const int maxPly = path_.empty() ? 0 : static_cast<int>(path_.size() - 1);
        const int fullMoves = (maxPly + 1) / 2;
        if (fullMoves > 0) {
            QColor moveMarker = accentColor;
            moveMarker.setAlpha(dark ? 34 : 24);
            QColor moveTick = accentColor;
            moveTick.setAlpha(dark ? 170 : 145);
            const double pixelsPerMove = plot.width() / static_cast<double>(fullMoves);
            for (int move = 1; move <= fullMoves; ++move) {
                const double x = plyToX(std::min(move * 2, maxPly), maxPly, plot);
                if (pixelsPerMove >= 18.0) {
                    painter.setPen(QPen(moveMarker, 1.1, Qt::SolidLine, Qt::RoundCap));
                    painter.drawLine(QPointF(x, plot.top() + 5), QPointF(x, plot.bottom() - 5));
                }
                const bool labeled = move == 1 || move == fullMoves || move % (fullMoves <= 20 ? 5 : 10) == 0;
                painter.setPen(QPen(moveTick, labeled ? 1.8 : 1.0, Qt::SolidLine, Qt::RoundCap));
                painter.drawLine(QPointF(x, plot.bottom() - 1), QPointF(x, plot.bottom() + (labeled ? 4 : 2)));
                if (labeled) {
                    const QString label = QString::number(move);
                    painter.setPen(mutedColor);
                    painter.drawText(QRectF(x - 15, plot.bottom() + 3, 30, 15),
                                     Qt::AlignHCenter | Qt::AlignTop, label);
                }
            }
        }
        if (maxPly > 0) {
            QColor cursorColor = accentColor;
            cursorColor.setAlpha(dark ? 150 : 120);
            const double x = plyToX(maxPly, maxPly, plot);
            painter.setPen(QPen(cursorColor, 1.4, Qt::DashLine, Qt::RoundCap));
            painter.drawLine(QPointF(x, plot.top() + 2), QPointF(x, plot.bottom() - 2));
        }
        painter.restore();

        QFont axisFont = painter.font();
        axisFont.setPointSizeF(std::max(8.0, axisFont.pointSizeF() - 1.0));
        painter.setFont(axisFont);
        painter.setPen(mutedColor);
        for (int step = -2; step <= 2; ++step) {
            const double value = static_cast<double>(step) * 2.5;
            const double y = valueToY(value, plot);
            QString label = value > 0 ? QStringLiteral("+%1").arg(value, 0, 'f', value == 5.0 ? 0 : 1)
                                      : value < 0 ? QStringLiteral("−%1").arg(-value, 0, 'f', value == -5.0 ? 0 : 1)
                                                  : QStringLiteral("0");
            if (step == 0) painter.setPen(textColor);
            else painter.setPen(mutedColor);
            painter.drawText(QRectF(3, y - 9, plot.left() - 9, 18), Qt::AlignRight | Qt::AlignVCenter, label);
        }
        painter.setPen(textColor);
        painter.drawText(QRectF(plot.left(), 3, plot.width() / 2.0, 17), Qt::AlignLeft | Qt::AlignVCenter,
                         QObject::tr("WHITE ADVANTAGE"));
        painter.drawText(QRectF(plot.left() + plot.width() / 2.0, 3, plot.width() / 2.0, 17),
                         Qt::AlignRight | Qt::AlignVCenter, QObject::tr("BLACK ADVANTAGE"));
        painter.setPen(mutedColor);
        painter.drawText(QRectF(2, plot.bottom() + 3, plot.left() - 7, 15),
                         Qt::AlignRight | Qt::AlignTop, QObject::tr("Move"));
        if (samples_.empty()) {
            painter.setPen(mutedColor);
            painter.drawText(plot.adjusted(8, 24, -8, -8), Qt::AlignCenter,
                             QObject::tr("Analyze positions to build the graph"));
            return;
        }

        painter.save();
        painter.setClipPath(plotClip);
        for (std::size_t index = 0; index < samples_.size(); ++index) {
            const auto& sample = samples_[index];
            if (sample.ply < 0 || sample.ply > maxPly) continue;
            const QPointF point(plyToX(sample.ply, maxPly, plot),
                                valueToY(scoreToGraphValue(sample.score), plot));
            for (std::size_t previousIndex = index; previousIndex > 0; --previousIndex) {
                const auto& previous = samples_[previousIndex - 1];
                if (previous.seriesId != sample.seriesId) continue;
                if (previous.ply + 1 == sample.ply && previous.ply >= 0 && previous.ply <= maxPly) {
                    const QPointF previousPoint(plyToX(previous.ply, maxPly, plot),
                                                valueToY(scoreToGraphValue(previous.score), plot));
                    QPainterPath area;
                    area.moveTo(previousPoint.x(), zeroY);
                    area.lineTo(previousPoint);
                    area.lineTo(point);
                    area.lineTo(point.x(), zeroY);
                    area.closeSubpath();
                    QColor fill = (scoreToGraphValue(previous.score) + scoreToGraphValue(sample.score)) >= 0.0
                        ? whiteAdvantage : blackAdvantage;
                    painter.fillPath(area, fill);
                    QPainterPath segment(previousPoint);
                    segment.lineTo(point);
                    painter.setPen(QPen(sample.color, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                    painter.drawPath(segment);
                }
                break;
            }
            const bool currentPosition = sample.ply == maxPly;
            if (currentPosition) {
                QColor halo = sample.color;
                halo.setAlpha(dark ? 80 : 48);
                painter.setPen(Qt::NoPen);
                painter.setBrush(halo);
                painter.drawEllipse(point, 8.0, 8.0);
            }
            painter.setPen(QPen(sample.color, currentPosition ? 2.2 : 1.1));
            painter.setBrush(sample.score.type == engine::ScoreType::Mate ? sample.color : palette().color(QPalette::Base));
            painter.drawEllipse(point, currentPosition ? 4.5 : 2.3, currentPosition ? 4.5 : 2.3);
            if (sample.score.type == engine::ScoreType::Mate) {
                painter.setPen(palette().text().color());
                painter.drawText(QRectF(point.x() + 5, point.y() - 10, 52, 18), Qt::AlignLeft | Qt::AlignVCenter,
                                 QString::fromStdString(engine::formatWhiteScore(sample.score)));
            }
        }
        painter.restore();
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton || samples_.empty()) return;
        const auto* nearest = nearestSample(event->position());
        if (nearest && nodeSelectionHandler_) nodeSelectionHandler_(nearest->nodeId);
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        const auto* nearest = nearestSample(event->position());
        if (!nearest) { QToolTip::hideText(); return; }
        QString text = nearest->seriesName + QStringLiteral(" · ") +
                       QString::fromStdString(engine::formatWhiteScore(nearest->score));
        if (nearest->wdl) text += QStringLiteral(" · ") + QString::fromStdString(engine::formatWhiteWdl(*nearest->wdl));
        QToolTip::showText(event->globalPosition().toPoint(), text, this);
    }

private:
    [[nodiscard]] QRectF plotRect() const {
        return QRectF(46, 25, std::max(1, width() - 58), std::max(1, height() - 59));
    }
    [[nodiscard]] static double scoreToGraphValue(const engine::WhitePerspectiveScore& score) {
        if (score.type == engine::ScoreType::Mate) return score.value < 0 ? -5.0 : 5.0;
        return std::clamp(static_cast<double>(score.value) / 100.0, -5.0, 5.0);
    }
    [[nodiscard]] static double valueToY(double value, const QRectF& plot) {
        return plot.top() + (5.0 - std::clamp(value, -5.0, 5.0)) / 10.0 * plot.height();
    }
    [[nodiscard]] static double plyToX(int ply, int maxPly, const QRectF& plot) {
        return plot.left() + (maxPly == 0 ? 0.0 : static_cast<double>(ply) / static_cast<double>(maxPly)) * plot.width();
    }
    [[nodiscard]] const EvaluationGraphSample* nearestSample(const QPointF& point) const {
        const QRectF plot = plotRect();
        const int maxPly = path_.empty() ? 0 : static_cast<int>(path_.size() - 1);
        const EvaluationGraphSample* nearest = nullptr;
        double best = 100.0;
        for (const auto& sample : samples_) {
            if (sample.ply < 0 || sample.ply > maxPly) continue;
            const QPointF location(plyToX(sample.ply, maxPly, plot), valueToY(scoreToGraphValue(sample.score), plot));
            const double distance = std::hypot(location.x() - point.x(), location.y() - point.y());
            if (distance < best) { best = distance; nearest = &sample; }
        }
        return best <= 12.0 ? nearest : nullptr;
    }

    std::vector<EvaluationGraphSample> samples_;
    std::vector<std::size_t> path_;
    NodeSelectionHandler nodeSelectionHandler_;
};

} // namespace zelyrachess::ui
