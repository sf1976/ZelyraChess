#pragma once

#include "engine/uci/uci_info.h"
#include <QColor>
#include <QMouseEvent>
#include <QPainter>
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
        setAccessibleDescription(QObject::tr("Shows recorded engine evaluations along the selected game line. Click a point to select its position."));
        setMinimumHeight(150);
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
        painter.fillRect(rect(), palette().base());
        const QRectF plot = plotRect();
        painter.setPen(palette().mid().color());
        painter.drawRect(plot);

        for (int step = -2; step <= 2; ++step) {
            const double value = static_cast<double>(step) * 2.5;
            const double y = valueToY(value, plot);
            painter.setPen(step == 0 ? palette().mid().color() : palette().midlight().color());
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            painter.setPen(palette().text().color());
            painter.drawText(QRectF(2, y - 9, plot.left() - 6, 18), Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(value, 'f', 1));
        }
        painter.setPen(palette().text().color());
        painter.drawText(QRectF(plot.left(), 2, plot.width() / 2.0, 18), Qt::AlignLeft | Qt::AlignVCenter,
                         QObject::tr("White +"));
        painter.drawText(QRectF(plot.left() + plot.width() / 2.0, 2, plot.width() / 2.0, 18),
                         Qt::AlignRight | Qt::AlignVCenter, QObject::tr("Black −"));
        painter.drawText(QRectF(plot.left(), plot.bottom() + 3, plot.width(), height() - plot.bottom() - 4),
                         Qt::AlignCenter, QObject::tr("Move number"));
        if (samples_.empty()) {
            painter.drawText(plot.adjusted(8, 24, -8, -8), Qt::AlignCenter,
                             QObject::tr("Analyze positions to build the graph"));
            return;
        }

        const int maxPly = path_.empty() ? 0 : static_cast<int>(path_.size() - 1);
        for (std::size_t index = 0; index < samples_.size(); ++index) {
            const auto& sample = samples_[index];
            if (sample.ply < 0 || sample.ply > maxPly) continue;
            const QPointF point(plyToX(sample.ply, maxPly, plot),
                                valueToY(scoreToGraphValue(sample.score), plot));
            for (std::size_t previousIndex = index; previousIndex > 0; --previousIndex) {
                const auto& previous = samples_[previousIndex - 1];
                if (previous.seriesId != sample.seriesId) continue;
                if (previous.ply + 1 == sample.ply && previous.ply >= 0 && previous.ply <= maxPly) {
                    painter.setPen(QPen(sample.color, 2));
                    painter.drawLine(QPointF(plyToX(previous.ply, maxPly, plot),
                                             valueToY(scoreToGraphValue(previous.score), plot)), point);
                }
                break;
            }
            painter.setPen(QPen(sample.color, 1.5));
            painter.setBrush(sample.score.type == engine::ScoreType::Mate ? sample.color : palette().base());
            painter.drawEllipse(point, 4.0, 4.0);
            if (sample.score.type == engine::ScoreType::Mate) {
                painter.setPen(palette().text().color());
                painter.drawText(QRectF(point.x() + 5, point.y() - 10, 52, 18), Qt::AlignLeft | Qt::AlignVCenter,
                                 QString::fromStdString(engine::formatWhiteScore(sample.score)));
            }
        }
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
        return QRectF(46, 22, std::max(1, width() - 56), std::max(1, height() - 49));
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
