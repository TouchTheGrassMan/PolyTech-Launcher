#include "ApplyGraphicsPreset.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QRegularExpression>
#include <QSet>

#include "Application.h"
#include "archive/ArchiveReader.h"
#include "minecraft/HardwareRating.h"
#include "settings/SettingsObject.h"
#include "translations/TranslationsModel.h"
#include "ui/dialogs/GraphicsPresetDialog.h"

namespace {

// Mirrors GraphicsPreset.choices() in the mod: same ids, same order.
const QStringList PRESET_IDS = { QStringLiteral("potato"), QStringLiteral("creeper"), QStringLiteral("reactor") };

// The potato card has its own picture in the launcher (the mod draws the vanilla poisonous potato).
const QString POTATO_ICON = QStringLiteral(":/obsidium/preset_potato.png");

// Must match HubConfig.GRAPHICS_PROMPT_VERSION in the mod.
const int GRAPHICS_PROMPT_VERSION = 1;

// Field of view of a new instance, in degrees (options.txt keeps (fov - 70) / 40).
const int DEFAULT_FOV = 85;

// Instance settings: the game language the launcher last set, and the version of the
// Dynamic Lights defaults it has written (raise it to write them once more everywhere).
const QString GAME_LANGUAGE_SETTING = QStringLiteral("ObsidiumGameLanguage");
const QString DYNAMIC_LIGHTS_SETTING = QStringLiteral("ObsidiumDynamicLightsDefaults");
const int DYNAMIC_LIGHTS_DEFAULTS = 1;

// Minecraft 1.20.1: options.txt data version and resource pack format.
const QString OPTIONS_VERSION = QStringLiteral("3465");
const int RESOURCE_PACK_FORMAT = 15;

QByteArray readFromArchive(const QString& archive, const QString& entry)
{
    if (archive.isEmpty())
        return {};
    MMCZip::ArchiveReader reader(archive);
    auto file = reader.goToFile(entry);
    return file ? file->readAll() : QByteArray();
}

QByteArray readFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QStringList splitLines(const QByteArray& data)
{
    QStringList lines = QString::fromUtf8(data).split('\n');
    for (QString& line : lines) {
        if (line.endsWith('\r'))
            line.chop(1);
    }
    return lines;
}

bool writeText(const QString& path, const QString& text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    file.write(text.toUtf8());
    return true;
}

QJsonObject readJsonObject(const QByteArray& data)
{
    const auto doc = QJsonDocument::fromJson(data);
    return doc.isObject() ? doc.object() : QJsonObject();
}

/** The subset of java.util.Properties the presets use: key=value / key:value, # and ! comments. */
QMap<QString, QString> parseProperties(const QByteArray& data)
{
    QMap<QString, QString> props;
    for (const QString& raw : splitLines(data)) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith('#') || line.startsWith('!'))
            continue;
        int sep = -1;
        for (int i = 0; i < line.size(); ++i) {
            if (line[i] == '=' || line[i] == ':') {
                sep = i;
                break;
            }
        }
        if (sep <= 0)
            continue;
        props.insert(line.left(sep).trimmed(), line.mid(sep + 1).trimmed());
    }
    return props;
}

QStringList jsonStringArray(const QString& value)
{
    QStringList out;
    for (const auto& item : QJsonDocument::fromJson(value.toUtf8()).array())
        out.append(item.toString());
    return out;
}

QString toJsonArray(const QStringList& list)
{
    return QString::fromUtf8(QJsonDocument(QJsonArray::fromStringList(list)).toJson(QJsonDocument::Compact));
}

/** Like Java's Double.toString for the values we use: 0.75, 1.0, 0.0. */
QString formatDouble(double value)
{
    QString text = QString::number(value, 'g', 15);
    if (!text.contains('.') && !text.contains('e'))
        text += QStringLiteral(".0");
    return text;
}

/** options.txt: "key:value" lines, in the file's own order. */
struct GameOptions {
    QStringList order;
    QMap<QString, QString> values;

    static GameOptions read(const QString& path)
    {
        GameOptions options;
        for (const QString& line : splitLines(readFile(path))) {
            const int sep = line.indexOf(':');
            if (sep > 0)
                options.set(line.left(sep), line.mid(sep + 1));
        }
        return options;
    }

    bool contains(const QString& key) const { return values.contains(key); }
    QString value(const QString& key) const { return values.value(key); }
    void set(const QString& key, const QString& value)
    {
        if (!values.contains(key))
            order.append(key);
        values.insert(key, value);
    }

    bool write(const QString& path)
    {
        // Without a version the game treats options.txt as ancient and runs data fixers on it.
        if (!values.contains(QStringLiteral("version"))) {
            order.prepend(QStringLiteral("version"));
            values.insert(QStringLiteral("version"), OPTIONS_VERSION);
        }
        QStringList lines;
        for (const QString& key : order)
            lines.append(key + ':' + values.value(key));
        return writeText(path, lines.join('\n') + '\n');
    }
};

/**
 * The Minecraft language for the launcher's one: "ru" -> "ru_ru", "pt_BR" -> "pt_br",
 * "ca@valencia" -> "val_es". Empty if Minecraft 1.20.1 has no such language.
 */
QString minecraftLanguage(const QString& launcherLanguage)
{
    // Minecraft 1.20.1 languages (assets/minecraft/lang)
    static const QSet<QString> known = {
        "af_za", "ar_sa", "ast_es", "az_az", "ba_ru", "bar", "be_by", "bg_bg", "br_fr", "brb", "bs_ba", "ca_es", "cs_cz", "cy_gb",
        "da_dk", "de_at", "de_ch", "de_de", "el_gr", "en_au", "en_ca", "en_gb", "en_nz", "en_pt", "en_ud", "en_us", "enp", "enws",
        "eo_uy", "es_ar", "es_cl", "es_ec", "es_es", "es_mx", "es_uy", "es_ve", "esan", "et_ee", "eu_es", "fa_ir", "fi_fi", "fil_ph",
        "fo_fo", "fr_ca", "fr_fr", "fra_de", "fur_it", "fy_nl", "ga_ie", "gd_gb", "gl_es", "haw_us", "he_il", "hi_in", "hr_hr",
        "hu_hu", "hy_am", "id_id", "ig_ng", "io_en", "is_is", "isv", "it_it", "ja_jp", "jbo_en", "ka_ge", "kk_kz", "kn_in", "ko_kr",
        "ksh", "kw_gb", "la_la", "lb_lu", "li_li", "lmo", "lol_us", "lt_lt", "lv_lv", "lzh", "mk_mk", "mn_mn", "ms_my", "mt_mt",
        "nah", "nds_de", "nl_be", "nl_nl", "nn_no", "no_no", "oc_fr", "ovd", "pl_pl", "pt_br", "pt_pt", "qya_aa", "ro_ro", "rpr",
        "ru_ru", "ry_ua", "sah_sah", "se_no", "sk_sk", "sl_si", "so_so", "sq_al", "sr_sp", "sv_se", "sxu", "szl", "ta_in", "th_th",
        "tl_ph", "tlh_aa", "tok", "tr_tr", "tt_ru", "uk_ua", "val_es", "vec_it", "vi_vn", "yi_de", "yo_ng", "zh_cn", "zh_hk",
        "zh_tw", "zlm_arab",
    };
    // the launcher's languages whose Minecraft code is not simply "xx_xx"
    static const QMap<QString, QString> special = {
        { "ca@valencia", "val_es" }, { "en@pirate", "en_pt" }, { "en@uwu", "en_us" }, { "en", "en_us" }, { "ar", "ar_sa" },
        { "be", "be_by" },        { "ca", "ca_es" },          { "cs", "cs_cz" },     { "cy", "cy_gb" },     { "da", "da_dk" },
        { "el", "el_gr" },        { "et", "et_ee" },          { "eu", "eu_es" },     { "fa", "fa_ir" },     { "fil", "fil_ph" },
        { "fur", "fur_it" },      { "fy", "fy_nl" },          { "ga", "ga_ie" },     { "gl", "gl_es" },     { "haw", "haw_us" },
        { "he", "he_il" },        { "hi", "hi_in" },          { "hy", "hy_am" },     { "ja", "ja_jp" },     { "ka", "ka_ge" },
        { "kk", "kk_kz" },        { "ko", "ko_kr" },          { "lb", "lb_lu" },     { "ms", "ms_my" },     { "nb", "no_no" },
        { "nn", "nn_no" },        { "sl", "sl_si" },          { "sq", "sq_al" },     { "sr", "sr_sp" },     { "sv", "sv_se" },
        { "ta", "ta_in" },        { "uk", "uk_ua" },          { "vec", "vec_it" },   { "vi", "vi_vn" },     { "zh", "zh_cn" },
        { "zh_Hant_HK", "zh_hk" }, { "af", "af_za" },          { "uz", "" },          { "lzh", "lzh" },      { "szl", "szl" },
        { "tok", "tok" }, { "tt", "tt_ru" },
    };
    const QString language = launcherLanguage.trimmed();
    if (language.isEmpty())
        return {};
    if (special.contains(language))
        return special.value(language);
    QString code = language.toLower();
    code.remove(QRegularExpression(QStringLiteral("@.*$")));
    if (known.contains(code))
        return code;
    // "de" -> "de_de", "pl" -> "pl_pl"
    const QString base = code.section('_', 0, 0);
    if (special.contains(base))
        return special.value(base);
    const QString doubled = base + '_' + base;
    return known.contains(doubled) ? doubled : QString();
}

/** Sodium Dynamic Lights' client config: [sodiumdynamiclights] in config/sodiumdynamiclights-client.toml. */
bool writeDynamicLights(const QString& path, const QMap<QString, QString>& wanted)
{
    // values as the mod's ForgeConfigSpec stores them: enums quoted, in capitals
    auto tomlValue = [](const QString& key, const QString& raw) {
        const QString value = raw.trimmed();
        if (key == QLatin1String("mode") || key == QLatin1String("creeper") || key == QLatin1String("tnt"))
            return '"' + value.toUpper() + '"';
        return value.toLower();
    };

    QStringList lines = splitLines(readFile(path));
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
        lines.removeLast();
    int section = -1;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].trimmed() == QLatin1String("[sodiumdynamiclights]")) {
            section = i;
            break;
        }
    }
    if (section < 0) {
        if (!lines.isEmpty())
            lines.append(QString());
        lines.append(QStringLiteral("[sodiumdynamiclights]"));
        section = static_cast<int>(lines.size()) - 1;
    }
    int end = section + 1;
    while (end < lines.size() && !lines[end].trimmed().startsWith('['))
        ++end;

    for (auto it = wanted.cbegin(); it != wanted.cend(); ++it) {
        const QString line = QStringLiteral("\t%1 = %2").arg(it.key(), tomlValue(it.key(), it.value()));
        const QRegularExpression keyLine(QStringLiteral("^\\s*%1\\s*=").arg(QRegularExpression::escape(it.key())));
        bool replaced = false;
        for (int i = section + 1; i < end; ++i) {
            if (keyLine.match(lines[i]).hasMatch()) {
                lines[i] = line;
                replaced = true;
            }
        }
        if (!replaced) {
            lines.insert(end, line);
            ++end;
        }
    }
    return writeText(path, lines.join('\n') + '\n');
}

}  // namespace

ApplyGraphicsPreset::ApplyGraphicsPreset(LaunchTask* parent, MinecraftInstance* instance) : LaunchStep(parent), m_instance(instance) {}

QString ApplyGraphicsPreset::findModJar() const
{
    const QDir mods(QDir(m_instance->gameRoot()).filePath(QStringLiteral("mods")));
    for (const QFileInfo& jar : mods.entryInfoList({ QStringLiteral("*.jar") }, QDir::Files, QDir::Name)) {
        if (!jar.fileName().contains(QStringLiteral("polytechhub"), Qt::CaseInsensitive))
            continue;
        if (!readFromArchive(jar.absoluteFilePath(), QStringLiteral("assets/polytechhub/graphics/potato.properties")).isEmpty())
            return jar.absoluteFilePath();
    }
    return {};
}

/** Same lookup as GraphicsSettings.load in the mod: config override first, then the jar. */
QByteArray ApplyGraphicsPreset::readPresetFile(const QString& modJar, const QString& id) const
{
    const QString override =
        QDir(m_instance->gameRoot()).filePath(QStringLiteral("config/polytechhub/graphics/%1.properties").arg(id));
    if (QFile::exists(override)) {
        const QByteArray data = readFile(override);
        if (!data.isEmpty())
            return data;
    }
    return readFromArchive(modJar, QStringLiteral("assets/polytechhub/graphics/%1.properties").arg(id));
}

void ApplyGraphicsPreset::executeTask()
{
    // No options.txt: the game has never run here (the player's settings are kept otherwise).
    const bool firstLaunch = !QFile::exists(QDir(m_instance->gameRoot()).filePath(QStringLiteral("options.txt")));
    const QString modJar = findModJar();

    // No PolyTech Hub in the pack (or the pack failed to download) — no presets to offer.
    if (firstLaunch && !modJar.isEmpty())
        offerPreset(modJar);
    applyGameDefaults(firstLaunch);
    applyDynamicLightsDefaults(modJar);
    emitSucceeded();
}

void ApplyGraphicsPreset::offerPreset(const QString& modJar)
{
    const QDir game(m_instance->gameRoot());

    // Already chosen (e.g. in game) — the mod's own rule from HubConfig.needsGraphicsPrompt.
    const QString clientJson = game.filePath(QStringLiteral("config/polytechhub/client.json"));
    {
        const QJsonObject client = readJsonObject(readFile(clientJson));
        const QString chosen = client.value(QStringLiteral("graphicsPreset")).toString(QStringLiteral("unset"));
        if (chosen != QLatin1String("unset") && client.value(QStringLiteral("graphicsPromptVersion")).toInt() >= GRAPHICS_PROMPT_VERSION)
            return;
    }

    // Texts come from the mod's own lang file so both choosers read the same.
    QJsonObject lang = readJsonObject(readFromArchive(modJar, QStringLiteral("assets/polytechhub/lang/ru_ru.json")));
    if (lang.isEmpty())
        lang = readJsonObject(readFromArchive(modJar, QStringLiteral("assets/polytechhub/lang/en_us.json")));
    auto text = [&lang](const QString& key, const QString& fallback) { return lang.value(key).toString(fallback); };

    GraphicsPromptTexts texts;
    texts.header = text(QStringLiteral("polytechhub.graphics.header"),
                        QStringLiteral("Давайте настроим качество изображения, как бы вы оценили свой компьютер?"));
    // the launcher's own line: the chooser here also says what suits the computer
    texts.footnote = tr("Вы сможете выбрать другой набор графики в настройках игры позднее");
    texts.confirm = text(QStringLiteral("polytechhub.graphics.confirm"), QStringLiteral("Подтвердить выбор"));
    texts.selectFirst = text(QStringLiteral("polytechhub.graphics.select_first"), QStringLiteral("Выберите вариант"));

    QVector<GraphicsPresetChoice> choices;
    for (const QString& id : PRESET_IDS) {
        GraphicsPresetChoice choice;
        choice.id = id;
        choice.title = text(QStringLiteral("polytechhub.graphics.%1.title").arg(id), id);
        choice.description = text(QStringLiteral("polytechhub.graphics.%1.desc").arg(id), QString());
        choice.icon = id == QLatin1String("potato")
                          ? QImage(POTATO_ICON)
                          : QImage::fromData(readFromArchive(modJar, QStringLiteral("assets/polytechhub/textures/gui/preset_%1.png").arg(id)));
        choices.append(choice);
    }

    // What this computer can take: the suggested preset is chosen in the dialog from the start.
    const HardwareRating::Assessment hardware = HardwareRating::assessThisComputer();
    emit logLine(tr("Graphics preset suggestion: %1").arg(hardware.describe()), MessageLevel::Launcher);

    GraphicsPresetDialog dialog(choices, texts, hardware);
    if (dialog.exec() != QDialog::Accepted) {
        // Nothing recorded: the mod offers its own chooser in game.
        emit logLine(tr("Graphics preset was not chosen, it will be offered in game."), MessageLevel::Launcher);
        return;
    }

    const QString id = dialog.selectedId();
    QString title = id;
    for (const auto& choice : choices) {
        if (choice.id == id)
            title = choice.title;
    }

    QString error;
    const QByteArray preset = readPresetFile(modJar, id);
    if (preset.isEmpty())
        error = tr("preset file not found");
    if (error.isEmpty() && applyPreset(id, preset, error) && recordChoice(id)) {
        emit logLine(tr("Graphics preset applied: %1").arg(title), MessageLevel::Launcher);
    } else {
        // Never block the launch over this; the mod will ask again in game.
        emit logLine(tr("Could not apply graphics preset %1: %2").arg(title, error.isEmpty() ? tr("write failed") : error),
                     MessageLevel::Warning);
    }
}

/**
 * What a new instance starts with, preset or not: a wider field of view and the launcher's
 * language. The language also follows the launcher later on: when it changes there, the game
 * switches to it on the next launch; a language picked in game stays until then.
 */
void ApplyGraphicsPreset::applyGameDefaults(bool firstLaunch)
{
    const QString optionsPath = QDir(m_instance->gameRoot()).filePath(QStringLiteral("options.txt"));
    GameOptions options = GameOptions::read(optionsPath);
    bool changed = false;

    if (firstLaunch && !options.contains(QStringLiteral("fov"))) {
        options.set(QStringLiteral("fov"), formatDouble((DEFAULT_FOV - 70) / 40.0));
        changed = true;
    }

    QString launcherLanguage = APPLICATION->translations() ? APPLICATION->translations()->selectedLanguage() : QString();
    if (launcherLanguage.isEmpty())
        launcherLanguage = APPLICATION->settings()->get(QStringLiteral("Language")).toString();
    const QString language = minecraftLanguage(launcherLanguage);
    auto settings = m_instance->settings();
    if (!settings->contains(GAME_LANGUAGE_SETTING))
        settings->registerSetting(GAME_LANGUAGE_SETTING, QString());
    if (!language.isEmpty() && (firstLaunch || settings->get(GAME_LANGUAGE_SETTING).toString() != language)) {
        if (options.value(QStringLiteral("lang")) != language) {
            options.set(QStringLiteral("lang"), language);
            changed = true;
            emit logLine(tr("Game language set to the launcher's: %1").arg(language), MessageLevel::Launcher);
        }
        settings->set(GAME_LANGUAGE_SETTING, language);
    }

    if (changed && !options.write(optionsPath))
        emit logLine(tr("Could not write options.txt"), MessageLevel::Warning);
}

/**
 * Sodium Dynamic Lights leaves the light of entities (dropped items, mobs and players holding
 * a torch) off. All presets switch it on; for instances set up before the presets did, the
 * chosen preset's values (or just that switch) are written once. Changes made in game later
 * are the player's.
 */
void ApplyGraphicsPreset::applyDynamicLightsDefaults(const QString& modJar)
{
    const QDir game(m_instance->gameRoot());
    bool installed = false;
    const QDir mods(game.filePath(QStringLiteral("mods")));
    for (const QString& jar : mods.entryList({ QStringLiteral("*.jar") }, QDir::Files)) {
        if (jar.contains(QStringLiteral("dynamiclights"), Qt::CaseInsensitive))
            installed = true;
    }
    if (!installed)
        return;

    auto settings = m_instance->settings();
    if (!settings->contains(DYNAMIC_LIGHTS_SETTING))
        settings->registerSetting(DYNAMIC_LIGHTS_SETTING, 0);
    if (settings->get(DYNAMIC_LIGHTS_SETTING).toInt() >= DYNAMIC_LIGHTS_DEFAULTS)
        return;

    // the preset chosen here or in game, if any
    QMap<QString, QString> wanted;
    const QJsonObject client = readJsonObject(readFile(game.filePath(QStringLiteral("config/polytechhub/client.json"))));
    const QString chosen = client.value(QStringLiteral("graphicsPreset")).toString();
    if (!modJar.isEmpty() && PRESET_IDS.contains(chosen)) {
        const auto preset = parseProperties(readPresetFile(modJar, chosen));
        for (auto it = preset.cbegin(); it != preset.cend(); ++it) {
            if (it.key().startsWith(QLatin1String("dynamicLights.")))
                wanted.insert(it.key().mid(14), it.value());
        }
    }
    if (wanted.isEmpty())
        wanted.insert(QStringLiteral("entities"), QStringLiteral("true"));

    if (writeDynamicLights(game.filePath(QStringLiteral("config/sodiumdynamiclights-client.toml")), wanted)) {
        settings->set(DYNAMIC_LIGHTS_SETTING, DYNAMIC_LIGHTS_DEFAULTS);
        emit logLine(tr("Dynamic Lights: light from entities and dropped items switched on"), MessageLevel::Launcher);
    } else {
        emit logLine(tr("Could not write the Dynamic Lights config"), MessageLevel::Warning);
    }
}

/**
 * Writes the preset to disk the way VanillaGraphicsApplier + OculusBridge apply it in
 * game: options.txt in the game's own value format, resource packs enabled/disabled
 * one by one (not a full list), shaders on/off and the shader pack in oculus.properties. Distant Horizons
 * is applied by the mod at startup.
 */
bool ApplyGraphicsPreset::applyPreset(const QString& id, const QByteArray& presetData, QString& error)
{
    const auto preset = parseProperties(presetData);
    if (preset.isEmpty()) {
        error = tr("preset %1 is empty").arg(id);
        return false;
    }
    auto get = [&preset](const QString& key) { return preset.value(key).trimmed(); };
    auto warn = [this](const QString& message) { emit logLine(tr("Graphics preset: %1").arg(message), MessageLevel::Warning); };

    const QDir game(m_instance->gameRoot());
    const QString optionsPath = game.filePath(QStringLiteral("options.txt"));

    // Current options.txt (absent on a first launch, merged anyway), order preserved.
    GameOptions options = GameOptions::read(optionsPath);
    auto set = [&options](const QString& key, const QString& value) { options.set(key, value); };

    // --- plain values ---
    for (const QString& key : { QStringLiteral("renderDistance"), QStringLiteral("simulationDistance"), QStringLiteral("biomeBlendRadius"),
                                QStringLiteral("maxFps"), QStringLiteral("mipmapLevels") }) {
        const QString raw = get(key);
        if (raw.isEmpty())
            continue;
        bool ok = false;
        const int value = raw.toInt(&ok);
        if (ok)
            set(key, QString::number(value));
        else
            warn(tr("%1 = %2 — expected an integer").arg(key, raw));
    }
    // (fullscreen: a preset is written here only on the first launch, so the game simply opens fullscreen)
    for (const QString& key : { QStringLiteral("ao"), QStringLiteral("entityShadows"), QStringLiteral("enableVsync"), QStringLiteral("bobView"),
                                QStringLiteral("fullscreen") }) {
        const QString raw = get(key).toLower();
        if (raw.isEmpty())
            continue;
        if (raw == QLatin1String("true") || raw == QLatin1String("false"))
            set(key, raw);
        else
            warn(tr("%1 = %2 — expected true or false").arg(key, raw));
    }
    for (const QString& key : { QStringLiteral("entityDistanceScaling"), QStringLiteral("screenEffectScale") }) {
        const QString raw = get(key);
        if (raw.isEmpty())
            continue;
        bool ok = false;
        const double value = raw.toDouble(&ok);
        if (ok)
            set(key, formatDouble(value));
        else
            warn(tr("%1 = %2 — expected a number").arg(key, raw));
    }

    // --- enums, in the game's own storage format ---
    auto setEnum = [&](const QString& key, const QMap<QString, QString>& values) {
        const QString raw = get(key).toLower();
        if (raw.isEmpty())
            return;
        if (values.contains(raw))
            set(key, values.value(raw));
        else
            warn(tr("%1 = %2 — unknown value").arg(key, raw));
    };
    setEnum(QStringLiteral("graphicsMode"), { { "fast", "0" }, { "0", "0" }, { "fancy", "1" }, { "1", "1" }, { "fabulous", "2" }, { "2", "2" } });
    setEnum(QStringLiteral("particles"),
            { { "all", "0" }, { "0", "0" }, { "decreased", "1" }, { "1", "1" }, { "minimal", "2" }, { "2", "2" } });
    setEnum(QStringLiteral("renderClouds"),
            { { "off", "\"false\"" }, { "false", "\"false\"" }, { "fast", "\"fast\"" }, { "fancy", "\"true\"" }, { "true", "\"true\"" } });
    setEnum(QStringLiteral("prioritizeChunkUpdates"), { { "none", "0" },
                                                         { "0", "0" },
                                                         { "player_affected", "1" },
                                                         { "1", "1" },
                                                         { "nearby", "2" },
                                                         { "2", "2" } });

    // --- resource packs: switch the named ones, leave the rest alone ---
    auto list = [&get](const QString& key) {
        QStringList out;
        for (const QString& part : get(key).split(',')) {
            if (!part.trimmed().isEmpty())
                out.append(part.trimmed());
        }
        return out;
    };
    const QStringList disable = list(QStringLiteral("resourcePacks.disable"));
    const QStringList enable = list(QStringLiteral("resourcePacks.enable"));
    if (!disable.isEmpty() || !enable.isEmpty()) {
        QStringList selected = jsonStringArray(options.value(QStringLiteral("resourcePacks")));
        const QStringList incompatibleBefore = jsonStringArray(options.value(QStringLiteral("incompatibleResourcePacks")));

        auto packPath = [&game](const QString& packId) {
            return packId.startsWith(QLatin1String("file/")) ? game.filePath(QStringLiteral("resourcepacks/") + packId.mid(5)) : QString();
        };

        for (const QString& packId : disable)
            selected.removeAll(packId);
        for (const QString& packId : enable) {
            if (selected.contains(packId))
                continue;
            const QString path = packPath(packId);
            if (!path.isEmpty() && !QFileInfo::exists(path)) {
                warn(tr("resource pack %1 not found — skipped").arg(packId));
                continue;
            }
            selected.append(packId);  // last = highest priority
        }

        // Like the mod: packs made for another version go to the incompatible list too,
        // or the game drops them on load. If unsure, list it — that is harmless.
        QStringList incompatible;
        for (const QString& packId : selected) {
            const QString path = packPath(packId);
            if (path.isEmpty()) {
                if (incompatibleBefore.contains(packId))
                    incompatible.append(packId);
                continue;
            }
            const QByteArray meta = QFileInfo(path).isDir() ? readFile(QDir(path).filePath(QStringLiteral("pack.mcmeta")))
                                                            : readFromArchive(path, QStringLiteral("pack.mcmeta"));
            const int format = readJsonObject(meta).value(QStringLiteral("pack")).toObject().value(QStringLiteral("pack_format")).toInt(-1);
            if (format != RESOURCE_PACK_FORMAT)
                incompatible.append(packId);
        }

        set(QStringLiteral("resourcePacks"), toJsonArray(selected));
        set(QStringLiteral("incompatibleResourcePacks"), toJsonArray(incompatible));
    }

    if (!options.write(optionsPath)) {
        error = tr("cannot write options.txt");
        return false;
    }

    // --- shaders: Oculus reads enableShaders and shaderPack at startup ---
    // Turning shaders on needs a pack too (a clean install has none chosen): the preset's
    // oculus.shaderPack if it is in shaderpacks/, else the player's own if it is there,
    // else the first pack in the folder. Same choice as OculusBridge in the mod.
    const QString shaders = get(QStringLiteral("oculus.enableShaders")).toLower();
    if (shaders == QLatin1String("true") || shaders == QLatin1String("false")) {
        bool oculus = false;
        const QDir mods(game.filePath(QStringLiteral("mods")));
        for (const QString& jar : mods.entryList({ QStringLiteral("*.jar") }, QDir::Files)) {
            if (jar.contains(QStringLiteral("oculus"), Qt::CaseInsensitive) || jar.contains(QStringLiteral("iris"), Qt::CaseInsensitive))
                oculus = true;
        }
        if (oculus) {
            const QString path = game.filePath(QStringLiteral("config/oculus.properties"));
            auto isKey = [](const QString& line, const QString& key) {
                const QString trimmed = line.trimmed();
                return trimmed.startsWith(key) &&
                       (trimmed.size() == key.size() || trimmed[key.size()] == '=' || trimmed[key.size()] == ':' || trimmed[key.size()].isSpace());
            };
            auto valueOf = [](const QString& line) {
                const QString trimmed = line.trimmed();
                const int sep = trimmed.indexOf(QRegularExpression(QStringLiteral("[=:]")));
                return sep < 0 ? QString() : trimmed.mid(sep + 1).trimmed();
            };
            const QStringList current = splitLines(readFile(path));

            // the pack to switch on (only when shaders are switched on)
            QString pack;
            if (shaders == QLatin1String("true")) {
                const QDir packsDir(game.filePath(QStringLiteral("shaderpacks")));
                QStringList packs;
                for (const QFileInfo& entry : packsDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
                    if ((entry.isFile() && entry.suffix().compare(QStringLiteral("zip"), Qt::CaseInsensitive) == 0) ||
                        (entry.isDir() && QDir(entry.filePath()).exists(QStringLiteral("shaders"))))
                        packs.append(entry.fileName());
                }
                packs.sort(Qt::CaseInsensitive);
                QString own;
                for (const QString& line : current) {
                    if (isKey(line, QStringLiteral("shaderPack")))
                        own = valueOf(line);
                }
                const QString wanted = get(QStringLiteral("oculus.shaderPack"));
                if (!wanted.isEmpty() && packs.contains(wanted))
                    pack = wanted;
                else if (!own.isEmpty() && packs.contains(own))
                    pack = own;
                else if (!packs.isEmpty())
                    pack = packs.first();
                if (!wanted.isEmpty() && pack != wanted)
                    warn(tr("shader pack %1 is not in shaderpacks").arg(wanted));
                if (pack.isEmpty())
                    warn(tr("no shader pack in shaderpacks: shaders are on without one"));
            }

            QStringList out;
            bool enabledWritten = false;
            bool packWritten = false;
            for (const QString& line : current) {
                if (isKey(line, QStringLiteral("enableShaders"))) {
                    out.append(QStringLiteral("enableShaders=") + shaders);
                    enabledWritten = true;
                } else if (!pack.isEmpty() && isKey(line, QStringLiteral("shaderPack"))) {
                    out.append(QStringLiteral("shaderPack=") + pack);
                    packWritten = true;
                } else if (!line.isEmpty()) {
                    out.append(line);
                }
            }
            if (!enabledWritten)
                out.append(QStringLiteral("enableShaders=") + shaders);
            if (!pack.isEmpty() && !packWritten)
                out.append(QStringLiteral("shaderPack=") + pack);
            if (!writeText(path, out.join('\n') + '\n')) {
                error = tr("cannot write oculus.properties");
                return false;
            }
        }
    } else if (!shaders.isEmpty()) {
        warn(tr("oculus.enableShaders = %1 — expected true or false").arg(shaders));
    }
    return true;
}

/**
 * Records the choice in the mod's config. graphicsApplied is left alone on purpose:
 * the mod sees "chosen but not applied" and applies the preset itself at startup,
 * which sets up Distant Horizons. Everything written above already matches, so for
 * the rest that is a no-op — no resource reload, no shader recompile.
 */
bool ApplyGraphicsPreset::recordChoice(const QString& id)
{
    const QString path = QDir(m_instance->gameRoot()).filePath(QStringLiteral("config/polytechhub/client.json"));
    QJsonObject client = readJsonObject(readFile(path));
    client.insert(QStringLiteral("graphicsPreset"), id);
    client.insert(QStringLiteral("graphicsPromptVersion"), GRAPHICS_PROMPT_VERSION);
    return writeText(path, QString::fromUtf8(QJsonDocument(client).toJson(QJsonDocument::Indented)));
}
