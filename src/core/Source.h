#pragma once
#include "core/Export.h"
#include "core/Property.h"
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QVariantMap>

namespace prisma {

class AudioChannel;
class AudioMixer;

/// Classe de base de toutes les sources (capture, image, texte, ... et sources de plugins).
/// Une source produit des images via frame(). Elle peut aussi alimenter le mixeur audio.
class PRISMA_EXPORT Source : public QObject {
    Q_OBJECT
public:
    explicit Source(QObject* parent = nullptr);
    ~Source() override;

    virtual QString typeId() const = 0;    ///< identifiant stable ("screen", "camera"...)
    virtual QString typeName() const = 0;  ///< nom affiché
    virtual PropertyDefs propertyDefs() const { return {}; }

    const QString& id() const { return m_id; }
    void setId(const QString& id) { m_id = id; }
    const QString& name() const { return m_name; }
    void setName(const QString& name);

    QVariantMap props() const { return m_props; }
    QVariant prop(const QString& key) const { return m_props.value(key); }
    /// Fusionne les valeurs, complète avec les valeurs par défaut puis appelle propsChanged().
    void setProps(const QVariantMap& values);

    /// Dernière image disponible (peut être nulle). Appelé depuis le thread principal.
    virtual QImage frame() { return m_frame; }
    /// Incrémenté à chaque nouvelle image : permet aux filtres de mettre en cache.
    quint64 frameId() const { return m_frameId; }

    /// Le mixeur est fourni par l'application au démarrage.
    static void setAudioMixer(AudioMixer* mixer);
    static AudioMixer* audioMixer();

protected:
    /// Appelé après chaque modification de propriétés (et à la création).
    virtual void propsChanged() {}
    void setFrame(const QImage& image);
    void bumpFrameId() { ++m_frameId; }
    /// Canal audio de cette source dans le mixeur (créé à la demande, nullptr sans mixeur).
    AudioChannel* audioChannel();

private:
    QString m_id, m_name;
    QVariantMap m_props;
    QImage m_frame;
    quint64 m_frameId = 0;
    QPointer<AudioChannel> m_audio;
};

} // namespace prisma
