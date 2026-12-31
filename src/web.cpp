// SPDX-License-Identifier: GPL-2.0-or-later
#include "web.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSaveFile>

QString Web::snapshot(const QString &entry, const QString &directory) {
    QFile file(entry);
    if (directory.isEmpty() || !file.open(QFile::ReadOnly))
        return {};
    auto page = file.read(maxSize + 1);
    if (page.isEmpty() || page.size() > maxSize || file.error() != QFile::NoError)
        return {};

    // Keep the Workshop document in an opaque origin. Only the outer document
    // controls policy. The inner document can use inline JS and embedded media.
    const QByteArray start = R"HTML(<!doctype html><meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data: blob:; media-src data: blob:; font-src data:; base-uri 'none'; form-action 'none'">
<meta http-equiv="x-dns-prefetch-control" content="off">
<style>body{margin:0}iframe{display:block;width:100vw;height:100vh;border:0}</style>
<script>
addEventListener('message', e => {
    if(e.source === frames[0] && (e.data === 'bridge-ready' || e.data === 'bridge-error'))
        document.title = e.data;
});
</script>
<iframe sandbox="allow-scripts" srcdoc="<!doctype html><script>
(() => {
    const host = window.parent;
    // WebEngine exposes mute only. Scale the last connection to each audio
    // destination so the page keeps control of its own mix and analysers.
    let level = 0;
    const outputs = new Map();
    const connect = AudioNode.prototype.connect;
    const disconnect = AudioNode.prototype.disconnect;
    AudioNode.prototype.connect = function(target, ...args) {
        if (target !== this.context.destination || !(this.context instanceof AudioContext))
            return connect.call(this, target, ...args);
        if (!outputs.has(target)) {
            const gain = this.context.createGain();
            gain.gain.value = level;
            connect.call(gain, target);
            outputs.set(target, gain);
            target.context.addEventListener('statechange', () => {
                if (target.context.state === 'closed') outputs.delete(target);
            });
        }
        connect.call(this, outputs.get(target), ...args);
        return target;
    };
    AudioNode.prototype.disconnect = function(...args) {
        if (outputs.has(args[0])) args[0] = outputs.get(args[0]);
        return disconnect.apply(this, args);
    };
    // Keep HTML audio/video's requested volume separate from the scaled
    // value. Media routed through Web Audio is already scaled above.
    const media = new Set(), requested = new WeakMap(), routed = new WeakSet();
    const volume = Object.getOwnPropertyDescriptor(HTMLMediaElement.prototype, 'volume');
    function scale(el, value = requested.get(el) ?? volume.get.call(el)) {
        if (!requested.has(el)) {
            const ref = new WeakRef(el);
            media.add(ref);
            cleanup.register(el, ref);
        }
        requested.set(el, value);
        volume.set.call(el, value * (routed.has(el) ? 1 : level));
    }
    const cleanup = new FinalizationRegistry(ref => media.delete(ref));
    Object.defineProperty(HTMLMediaElement.prototype, 'volume', {
        ...volume,
        get() { return requested.get(this) ?? volume.get.call(this) },
        set(value) {
            const n = Number(value);
            if (!(n >= 0 && n <= 1)) return volume.set.call(this, value);
            scale(this, n);
        }
    });
    const source = AudioContext.prototype.createMediaElementSource;
    AudioContext.prototype.createMediaElementSource = function(el) {
        const node = source.call(this, el);
        routed.add(el);
        scale(el);
        return node;
    };
    const play = HTMLMediaElement.prototype.play;
    HTMLMediaElement.prototype.play = function() {
        scale(this);
        return play.call(this);
    };
    addEventListener('play', e => {
        if (e.target instanceof HTMLMediaElement) scale(e.target);
    }, true);
    addEventListener('message', e => {
        const v = e.data?.bridgeVolume;
        if (e.source !== host || !Number.isFinite(v) || v < 0 || v > 1) return;
        level = v;
        for (const gain of outputs.values()) gain.gain.setTargetAtTime(v, gain.context.currentTime, .01);
        for (const ref of media) {
            const el = ref.deref();
            if (el) scale(el);
        }
    });
    // The parent can supply local hover coordinates, never a click or a key.
    // Preview windows receive real browser events and need no forwarding.
    let target, last, nativeMotion = false;
    addEventListener('pointermove', e => { if (e.isTrusted) nativeMotion = true }, true);
    addEventListener('pointerleave', e => { if (e.isTrusted) nativeMotion = false }, true);
    function motion(node, kind, opts) {
        node.dispatchEvent(new PointerEvent('pointer' + kind, opts));
        node.dispatchEvent(new MouseEvent('mouse' + kind, opts));
    }
    addEventListener('message', e => {
        if (e.source !== host || nativeMotion || e.data?.bridgeMotion === undefined) return;
        const p = e.data.bridgeMotion;
        const inside = Array.isArray(p) && p.length === 2 && p.every(v => Number.isFinite(v) && v >= 0 && v < 1);
        const x = inside ? p[0] * innerWidth : 0, y = inside ? p[1] * innerHeight : 0;
        const node = inside ? document.elementFromPoint(x, y) : null;
        if (target && target !== node) motion(target, 'leave', last);
        if (!node) {
            if (target && target !== document.documentElement) motion(document.documentElement, 'leave', last);
            target = null;
            return;
        }
        last = {clientX:x, clientY:y, pointerType:'mouse', pointerId:1, isPrimary:true, buttons:0};
        if (target !== node) motion(node, 'enter', last);
        target = node;
        motion(node, 'move', {...last, bubbles:true, composed:true});
    });
    let failed = false;
    function fail() { failed = true; host.postMessage('bridge-error','*') }
    addEventListener('error', fail);
    addEventListener('securitypolicyviolation', event => {
        if (event.effectiveDirective.startsWith('script-src') ||
            event.effectiveDirective.startsWith('style-src')) fail();
    });
    addEventListener('load', () => requestAnimationFrame(() => requestAnimationFrame(() => {
        if (!failed) host.postMessage('bridge-ready','*')
    })));
})();
</script>)HTML";
    const QByteArray end = "\"></iframe>";
    page.replace("&", "&amp;").replace("\"", "&quot;");
    QCryptographicHash digest(QCryptographicHash::Sha256);
    for (const auto part : {QByteArrayView(start), QByteArrayView(page), QByteArrayView(end)})
        digest.addData(part);
    const auto id = digest.result().toHex();
    if (!QDir().mkpath(directory))
        return {};
    const auto path = QDir(directory).filePath(QString::fromLatin1(id) + ".html");
    QSaveFile out(path);
    if (!out.open(QFile::WriteOnly) || !out.setPermissions(QFile::ReadOwner | QFile::WriteOwner) ||
        out.write(start) != start.size() || out.write(page) != page.size() || out.write(end) != end.size() ||
        !out.commit())
        return {};
    return path;
}
