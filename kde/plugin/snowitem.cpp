// Elemento QML con il motore di SnowDesk, per lo sfondo di Plasma 6. Il motore gira su un thread suo:
// plasmashell deve solo mostrare l'ultimo fotogramma.
#include <QDropEvent>
#include <QElapsedTimer>
#include <QImage>
#include <QMouseEvent>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickWindow>
#include <QSGSimpleTextureNode>
#include <QTimer>
#include <QUrl>
#include <QtQml>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include "host.h"

class SnowItem : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(QVariantList params MEMBER m_params WRITE setParams)
    Q_PROPERTY(bool running MEMBER m_running WRITE setRunning)
    Q_PROPERTY(int fps MEMBER m_fps WRITE setFps)
    Q_PROPERTY(int seed MEMBER m_seed WRITE setSeed)
    Q_PROPERTY(int raise MEMBER m_raise WRITE setRaise)      // altezza della base in piu', in per mille dello schermo
    Q_PROPERTY(int sky MEMBER m_sky WRITE setSky)            // 0 notte, 1 giorno, 2 segue l'ora
    Q_PROPERTY(QUrl image MEMBER m_image WRITE setImage)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    using Job = std::function<void(Host&)>;
    struct Seen { QString look; std::vector<float> base; bool pending = false; };

    QVariantList m_params; bool m_running = true; int m_sky = 0, m_fps = 30, m_seed = 7, m_raise = 0; QUrl m_image; QString m_status;
    std::thread m_thread; std::mutex m_mx; std::condition_variable m_cv; std::vector<Job> m_jobs; QImage m_front; bool m_quit = false, m_go = false; int m_ms = 33;
    QTimer m_poll, m_resize; QElapsedTimer m_clock; QPointer<QQuickWindow> m_win; QHash<QString, Seen> m_seen; QPointer<QQuickItem> m_area;
    double m_scale = 1; int m_floor = -1; QSize m_size; QPointF m_last, m_press, m_vel; qint64 m_lastT = 0; bool m_havePos = false, m_drag = false; QString m_pressIcon; QSet<QString> m_selected; QList<QPair<QString, QRectF>> m_rects;

public:
    SnowItem() {
        setFlag(ItemHasContents); m_clock.start();
        m_poll.setInterval(250); connect(&m_poll, &QTimer::timeout, this, &SnowItem::scan); m_poll.start();
        m_resize.setSingleShot(true); m_resize.setInterval(120); connect(&m_resize, &QTimer::timeout, this, &SnowItem::rebuild);
        connect(this, &QQuickItem::windowChanged, this, [this](QQuickWindow* w) { if (m_win) m_win->removeEventFilter(this); m_win = w; if (w) w->installEventFilter(this); m_resize.start(); });
        m_thread = std::thread([this] { loop(); });
    }
    ~SnowItem() override { { std::lock_guard<std::mutex> l(m_mx); m_quit = true; } m_cv.notify_all(); m_thread.join(); }
    QString status() const { return m_status; }

    void setParams(const QVariantList& v) {
        m_params = v; if (v.size() != Host::NPARAM) return;
        std::array<int, Host::NPARAM> a; for (int i = 0; i < Host::NPARAM; i++) a[i] = v[i].toInt(); post([a](Host& h) { h.apply(a.data()); });
    }
    void setRunning(bool r) { m_running = r; { std::lock_guard<std::mutex> l(m_mx); m_go = r && !m_size.isEmpty(); } m_cv.notify_all(); }
    void setFps(int f) { m_fps = f; std::lock_guard<std::mutex> l(m_mx); m_ms = 1000 / std::max(10, std::min(120, f)); }
    void setSky(int s) { m_sky = s; post([s](Host& h) { h.setSky(s); }); }
    void setSeed(int s) { if (s != m_seed) { m_seed = s; m_floor = -1; m_resize.start(); } }
    void setRaise(int r) { if (r != m_raise) { m_raise = r; m_resize.start(); } }
    void setImage(const QUrl& u) { if (u != m_image) { m_image = u; m_floor = -1; m_resize.start(); } }
    Q_INVOKABLE void cat() { post([](Host& h) { h.W.startCat(); }); }
    Q_INVOKABLE void clear() { post([](Host& h) { h.clearSnow(); }); }
Q_SIGNALS:
    void statusChanged();

protected:
    void geometryChange(const QRectF& a, const QRectF& b) override { QQuickItem::geometryChange(a, b); m_resize.start(); }
    QSGNode* updatePaintNode(QSGNode* old, UpdatePaintNodeData*) override {
        QImage f; { std::lock_guard<std::mutex> l(m_mx); f = m_front; }
        auto* n = static_cast<QSGSimpleTextureNode*>(old); if (f.isNull() || !window()) return old;
        if (!n) { n = new QSGSimpleTextureNode; n->setOwnsTexture(true); n->setFiltering(QSGTexture::Linear); }
        n->setTexture(window()->createTextureFromImage(f, QQuickWindow::TextureIsOpaque)); n->setRect(boundingRect()); return n;
    }
    // Gli eventi del desktop passano prima di qui: si osservano senza trattenerli.
    bool eventFilter(QObject* o, QEvent* e) override {
        switch (e->type()) {
        case QEvent::MouseMove: pointer(static_cast<QMouseEvent*>(e)->position(), false); break;
        case QEvent::MouseButtonPress: m_press = static_cast<QMouseEvent*>(e)->position(); m_pressIcon = iconAt(m_press); break;
        case QEvent::MouseButtonRelease: endDrag(); break;
        case QEvent::DragEnter: case QEvent::DragMove: if (!m_pressIcon.isEmpty()) pointer(static_cast<QDragMoveEvent*>(e)->position(), true); break;
        case QEvent::DragLeave: case QEvent::Drop: endDrag(); m_pressIcon.clear(); break;
        case QEvent::Leave: m_havePos = false; break;
        default: break;
        }
        return QQuickItem::eventFilter(o, e);
    }

private:
    static bool debug() { static const bool d = qEnvironmentVariableIsSet("SNOWDESK_DEBUG"); return d; }
    void post(Job j) { { std::lock_guard<std::mutex> l(m_mx); if (m_jobs.size() < 400) m_jobs.push_back(std::move(j)); } m_cv.notify_all(); }
    void loop() {
        Host h; QElapsedTimer t; t.start(); qint64 last = 0;
        for (;;) {
            std::vector<Job> jobs; int ms; bool go;
            { std::unique_lock<std::mutex> l(m_mx); m_cv.wait(l, [this] { return m_quit || m_go || !m_jobs.empty(); }); if (m_quit) return; jobs.swap(m_jobs); ms = m_ms; go = m_go; }
            for (auto& j : jobs) j(h);
            if (!go || !h.w) { last = t.elapsed(); continue; }
            const qint64 now = t.elapsed(); const float dt = std::min(.05f, std::max(.001f, (now - last) / 1000.f)); last = now;
            h.step(dt); h.render();
            QImage f(h.w, h.h, QImage::Format_RGB32); for (int y = 0; y < h.h; y++) memcpy(f.scanLine(y), h.px.data() + (size_t)y * h.w, (size_t)h.w * 4);
            { std::lock_guard<std::mutex> l(m_mx); m_front = f; } QMetaObject::invokeMethod(this, "update", Qt::QueuedConnection);
            std::unique_lock<std::mutex> l(m_mx); m_cv.wait_for(l, std::chrono::milliseconds(std::max<qint64>(1, ms - (t.elapsed() - now))), [this] { return m_quit; });
        }
    }
    void rebuild() {
        if (!window() || width() < 16 || height() < 16) return;
        const double dpr = window()->effectiveDevicePixelRatio(); m_scale = dpr * std::min(1.0, 2560 / (width() * dpr));      // oltre 2560 pixel ingrandisce la scheda grafica
        const QSize sz(qRound(width() * m_scale), qRound(height() * m_scale)); double bottom = height();
        if (QQuickItem* a = area()) { const QRectF r = a->property("availableScreenRect").toRectF(); if (r.height() > height() * .5) bottom = std::min(bottom, r.y() + r.height()); }
        const int fl = qRound((bottom - height() * m_raise / 1000.0) * m_scale); if (sz == m_size && fl == m_floor) return;
        m_size = sz; m_floor = fl; auto img = std::make_shared<std::vector<uint32_t>>();
        if (!m_image.isEmpty()) {
            QImage q(m_image.isLocalFile() ? m_image.toLocalFile() : m_image.toString());
            if (!q.isNull()) { q = q.scaled(sz, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation); q = q.copy((q.width() - sz.width()) / 2, (q.height() - sz.height()) / 2, sz.width(), sz.height()).convertToFormat(QImage::Format_RGB32); img->resize((size_t)sz.width() * sz.height()); for (int y = 0; y < sz.height(); y++) memcpy(img->data() + (size_t)y * sz.width(), q.constScanLine(y), (size_t)sz.width() * 4); }
        }
        const float S = float(m_scale); const uint32_t seed = (uint32_t)m_seed; post([=](Host& h) { h.resize(sz.width(), sz.height(), fl, S, seed, img->empty() ? nullptr : img->data()); });
        m_rects.clear(); setRunning(m_running); scan();
    }
    static bool has(QObject* o, const char* n) { return o->metaObject()->indexOfProperty(n) >= 0; }
    QQuickItem* area() {                                   // l'elemento del desktop che conosce lo spazio libero dal pannello
        if (m_area) return m_area;
        for (QQuickItem* i = this; i && !m_area; i = i->parentItem()) for (QQuickItem* c : i->childItems()) if (has(c, "availableScreenRect")) { m_area = c; break; }
        if (!m_area && window()) { QList<QQuickItem*> q{ window()->contentItem() }; for (int d = 0; !q.isEmpty() && d < 3000 && !m_area; d++) { QQuickItem* i = q.takeFirst(); if (has(i, "availableScreenRect")) m_area = i; q += i->childItems(); } }
        return m_area;
    }
    static QString title(QQuickItem* d) { return d->property(has(d, "display") ? "display" : "name").toString(); }    // cambia fra le versioni di Plasma 6
    void collect(QQuickItem* i, QList<QQuickItem*>& out, int depth) {
        if (depth > 40 || i == this) return;
        if (has(i, "iconArea") && has(i, "labelArea") && has(i, "blank")) { if (i->isVisible() && !i->property("blank").toBool()) out += i; return; }
        for (QQuickItem* c : i->childItems()) if (c->isVisible()) collect(c, out, depth + 1);
    }
    // Quattro volte al secondo: dove sono le icone, che forma hanno, dove finisce lo spazio libero.
    void scan() {
        if (!window() || m_size.isEmpty()) return;
        if (QQuickItem* a = area()) { const QRectF r = a->property("availableScreenRect").toRectF(); if (r.height() > height() * .5) { const int fl = qRound((std::min(height(), r.y() + r.height()) - height() * m_raise / 1000.0) * m_scale); if (fl != m_floor && !m_resize.isActive()) m_resize.start(); } }
        QList<QQuickItem*> all; collect(window()->contentItem(), all, 0); QHash<QString, int> twins; struct P { std::string key; float x, y; std::vector<float> base; }; auto list = std::make_shared<std::vector<P>>(); m_rects.clear(); if (!m_drag) m_selected.clear();
        for (QQuickItem* d : all) {
            auto* icon = qvariant_cast<QQuickItem*>(d->property("iconArea")); if (!icon || icon->width() < 8) continue;
            const double side = std::max(icon->width(), icon->height()); const QPointF c = icon->mapToItem(this, QPointF(icon->width() / 2, icon->height() / 2)); const int size = qRound(side * m_scale);
            if (c.x() < 0 || c.y() < 0 || c.x() > width() || c.y() > height()) continue;
            QString name = title(d); name += QLatin1Char('#') + QString::number(twins[name]++); const QString look = QString::number(size); m_rects.append({ name, d->mapRectToItem(this, QRectF(0, 0, d->width(), d->height())) });
            if (!m_drag && d->property("selected").toBool()) m_selected.insert(name);
            Seen& s = m_seen[name]; if (s.look != look && !s.pending) shape(name, icon, size, look);
            std::vector<float> base = (int)s.base.size() == size ? s.base : iconShape(size, 2);
            list->push_back({ name.toStdString(), float((c.x() - side / 2) * m_scale), float((c.y() - side / 2) * m_scale), std::move(base) });
        }
        post([list](Host& h) { h.beginIcons(); for (auto& p : *list) h.place(p.key, std::round(p.x), std::round(p.y), p.base); h.endIcons(); });
        const QString st = QStringLiteral("icone %1, base %2/%3").arg(all.size()).arg(m_floor).arg(m_size.height()); if (st != m_status) { m_status = st; Q_EMIT statusChanged(); if (debug()) { qWarning("SNOWDESK %s", qPrintable(st)); if (!m_rects.isEmpty()) { const QPointF q = mapToGlobal(m_rects.first().second.center()); qWarning("SNOWDESK prima icona %d,%d", int(q.x()), int(q.y() - 12)); } } }
    }
    // Il profilo vero dell'icona, dalla sua trasparenza.
    void shape(const QString& name, QQuickItem* icon, int size, const QString& look) {
        const double k = size / std::max(icon->width(), icon->height()); const QSize gs(qMax(1, qRound(icon->width() * k)), qMax(1, qRound(icon->height() * k)));
        auto g = icon->grabToImage(gs); if (!g) return;
        m_seen[name].pending = true;
        connect(g.data(), &QQuickItemGrabResult::ready, this, [this, g, name, size, look] {
            const QImage q = g->image().convertToFormat(QImage::Format_ARGB32); Seen& s = m_seen[name]; s.pending = false; s.look = look; std::vector<float> b(size, NOBASE); const int ox = (size - q.width()) / 2, oy = (size - q.height()) / 2; int n = 0;
            for (int x = 0; x < q.width(); x++) for (int y = 0; y < q.height(); y++) if (qAlpha(q.pixel(x, y)) > 110) { if (ox + x >= 0 && ox + x < size) { b[ox + x] = float(oy + y); n++; } break; }
            s.base = n >= size / 6 ? b : iconShape(size, 2);
        });
    }
    QString iconAt(const QPointF& scene) const { const QPointF p = mapFromScene(scene); for (auto& r : m_rects) if (r.second.contains(p)) return r.first; return {}; }
    void pointer(const QPointF& scene, bool drag) {
        const QPointF p = mapFromScene(scene); const qint64 t = m_clock.elapsed(); const float dt = std::max<qint64>(4, t - m_lastT) / 1000.f; const float S = float(m_scale);
        if (m_havePos) { const double a = 1 - std::exp(-dt / .05); m_vel += ((p - m_last) / dt - m_vel) * a; }
        if (drag) {
            if (!m_drag) { m_drag = true; if (debug()) qWarning("SNOWDESK trascino %s", qPrintable(m_pressIcon)); m_vel = {};
                // Plasma nasconde le icone un attimo prima di cominciare: vale la selezione dell'ultima lettura
                QSet<QString> keys = m_selected.contains(m_pressIcon) ? m_selected : QSet<QString>{}; keys.insert(m_pressIcon);
                for (const QString& n : keys) post([k = n.toStdString()](Host& h) { h.beginDrag(k); }); }
            const QPointF d = p - mapFromScene(m_press); const float dx = d.x() * S, dy = d.y() * S, vx = m_vel.x() * S, vy = m_vel.y() * S; post([=](Host& h) { h.dragTo(dx, dy, vx, vy); });
        } else if (m_havePos && dt < .4f) { const float x0 = m_last.x() * S, y0 = m_last.y() * S, x1 = p.x() * S, y1 = p.y() * S; post([=](Host& h) { h.W.brush(x0, y0, x1, y1, dt); }); }
        m_last = p; m_lastT = t; m_havePos = true;
    }
    void endDrag() { if (!m_drag) return; m_drag = false; if (debug()) post([](Host& h) { for (auto& i : h.icons) if (i.second.st == Host::DRAG) qWarning("SNOWDESK rilascio %s, neve %.0f", i.first.c_str(), i.second.s->total()); }); post([](Host& h) { h.endDrag(); }); }
};

class SnowDeskPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
public:
    void registerTypes(const char* uri) override { qmlRegisterType<SnowItem>(uri, 1, 0, "Snow"); }
};
#include "snowitem.moc"
