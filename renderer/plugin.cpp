// SPDX-License-Identifier: GPL-2.0-or-later
#include <QQmlExtensionPlugin>
#include <SceneBackend.hpp>

// Register just the scene player. No browser, Steam client, desktop shortcuts
// or process-wide environment changes belong in this module.
class BridgeScenePlugin final : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
  public:
    void registerTypes(const char *uri) override {
        qmlRegisterType<scenebackend::SceneObject>(uri, 1, 0, "SceneViewer");
    }
};

#include "plugin.moc"
