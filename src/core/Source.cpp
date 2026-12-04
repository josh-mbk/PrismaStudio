#include "core/Source.h"
#include "audio/AudioMixer.h"
#include <QUuid>

namespace prisma {

namespace {
AudioMixer*& mixerRef() {
    static AudioMixer* mixer = nullptr;
    return mixer;
}
} // namespace

void Source::setAudioMixer(AudioMixer* mixer) { mixerRef() = mixer; }
AudioMixer* Source::audioMixer() { return mixerRef(); }

Source::Source(QObject* parent)
    : QObject(parent), m_id(QUuid::createUuid().toString(QUuid::WithoutBraces)) {}

Source::~Source() {
    if (m_audio && mixerRef())
        mixerRef()->removeChannel(m_audio);
}

void Source::setName(const QString& name) {
    m_name = name;
    if (m_audio)
        m_audio->setName(name);
}

void Source::setProps(const QVariantMap& values) {
    for (auto it = values.begin(); it != values.end(); ++it)
        m_props[it.key()] = it.value();
    for (const PropertyDef& def : propertyDefs())
        if (!m_props.contains(def.key))
            m_props[def.key] = def.defaultValue;
    propsChanged();
}

void Source::setFrame(const QImage& image) {
    m_frame = image;
    ++m_frameId;
}

AudioChannel* Source::audioChannel() {
    if (!m_audio && mixerRef())
        m_audio = mixerRef()->addChannel(m_name.isEmpty() ? typeName() : m_name);
    return m_audio;
}

} // namespace prisma
