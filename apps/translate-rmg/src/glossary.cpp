#include "glossary.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace {

const char *const kStarter = R"(<!-- markdownlint-disable MD013 -->

# Glossário - Engenharia Elétrica

Termos em inglês e a tradução que o Translate RMG deve usar. Edite à
vontade: o app relê este arquivo ao abrir e quando você clicar em "Glossário".

| Inglês                 | Português                      |
| ---------------------- | ------------------------------ |
| alternating current    | corrente alternada             |
| ampacity               | ampacidade                     |
| apparent power         | potência aparente              |
| armature               | armadura                       |
| brushless              | sem escovas                    |
| buck converter         | conversor abaixador            |
| busbar                 | barramento                     |
| circuit breaker        | disjuntor                      |
| commutator             | comutador                      |
| conductor              | condutor                       |
| core loss              | perda no núcleo                |
| current transformer    | transformador de corrente      |
| derating               | redução de capacidade          |
| dielectric             | dielétrico                     |
| direct current         | corrente contínua              |
| distribution           | distribuição                   |
| duty cycle             | ciclo de trabalho              |
| eddy current           | corrente de Foucault           |
| efficiency             | rendimento                     |
| excitation             | excitação                      |
| field winding          | enrolamento de campo           |
| gate driver            | driver de gatilho              |
| governor               | regulador de velocidade        |
| grounding              | aterramento                    |
| harmonic               | harmônico                      |
| heat sink              | dissipador de calor            |
| hysteresis             | histerese                      |
| impedance              | impedância                     |
| inductance             | indutância                     |
| induction motor        | motor de indução               |
| inverter               | inversor                       |
| leakage flux           | fluxo de dispersão             |
| locked rotor           | rotor bloqueado                |
| magnetic flux          | fluxo magnético                |
| neutral conductor      | condutor neutro                |
| no-load                | a vazio                        |
| open circuit           | circuito aberto                |
| per-unit               | por unidade                    |
| phasor                 | fasor                          |
| power factor           | fator de potência              |
| power grid             | rede elétrica                  |
| pulse-width modulation | modulação por largura de pulso |
| rated power            | potência nominal               |
| reactive power         | potência reativa               |
| rectifier              | retificador                    |
| reluctance             | relutância                     |
| rotor                  | rotor                          |
| short circuit          | curto-circuito                 |
| slip                   | escorregamento                 |
| stator                 | estator                        |
| substation             | subestação                     |
| surge arrester         | para-raios                     |
| switching frequency    | frequência de comutação        |
| synchronous machine    | máquina síncrona               |
| thermal resistance     | resistência térmica            |
| three-phase            | trifásico                      |
| thyristor              | tiristor                       |
| torque                 | conjugado                      |
| transformer            | transformador                  |
| transmission line      | linha de transmissão           |
| voltage drop           | queda de tensão                |
| winding                | enrolamento                    |
)";

bool separator(const QString &cell) {
    if (cell.isEmpty())
        return false;
    for (const QChar character : cell)
        if (character != '-' && character != ':' && character != ' ')
            return false;
    return cell.contains('-');
}

}  // namespace

Glossary::Glossary(const QString &path) : m_path(path.isEmpty() ? defaultPath() : path) {}

QString Glossary::defaultPath() {
    return QDir::homePath() + "/Documents/Obsidian Vault/Glossário - Engenharia Elétrica.md";
}

QList<Glossary::Entry> Glossary::parse(const QString &markdown) {
    QList<Entry> entries;
    QSet<QString> seen;
    const QStringList lines = markdown.split('\n');
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.startsWith('|'))
            continue;
        QStringList cells = trimmed.split('|');
        // A table row starts and ends with '|', so the first and last split
        // pieces are empty.
        if (!cells.isEmpty() && cells.first().trimmed().isEmpty())
            cells.removeFirst();
        if (!cells.isEmpty() && cells.last().trimmed().isEmpty())
            cells.removeLast();
        if (cells.size() < 2)
            continue;
        const QString term = cells.at(0).trimmed();
        const QString translation = cells.at(1).trimmed();
        if (term.isEmpty() || translation.isEmpty())
            continue;
        if (separator(term) || separator(translation))
            continue;
        const QString key = term.toCaseFolded();
        if (key == "inglês" || key == "termo" || key == "original" || key == "english")
            continue;
        if (seen.contains(key))
            continue;
        seen.insert(key);
        entries.append({term, translation});
    }
    return entries;
}

bool Glossary::ensureStarterFile(const QString &path, QString *error) {
    if (QFileInfo::exists(path))
        return true;
    const QDir directory = QFileInfo(path).absoluteDir();
    if (!directory.exists() && !QDir().mkpath(directory.absolutePath())) {
        if (error)
            *error = QStringLiteral("não foi possível criar %1").arg(directory.absolutePath());
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    file.write(kStarter);
    return true;
}

void Glossary::reload() {
    m_entries.clear();
    QFile file(m_path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        m_entries = parse(QString::fromUtf8(file.readAll()));
}

QString Glossary::mask(const QString &text) const {
    if (m_entries.isEmpty() || text.isEmpty())
        return text;

    // Longest terms first, so "power factor" wins over "power" and the token
    // left behind cannot match a shorter term.
    QList<int> order;
    order.reserve(m_entries.size());
    for (int index = 0; index < m_entries.size(); ++index)
        order.append(index);
    std::sort(order.begin(), order.end(), [this](int left, int right) {
        return m_entries.at(left).term.size() > m_entries.at(right).term.size();
    });

    QString masked = text;
    for (const int index : order) {
        const QString term = m_entries.at(index).term;
        const QRegularExpression expression(
            QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(term)),
            QRegularExpression::CaseInsensitiveOption);
        masked.replace(expression, QStringLiteral("[[%1]]").arg(index));
    }
    return masked;
}

QString Glossary::unmask(const QString &translated, bool useTranslation) const {
    static const QRegularExpression token(QStringLiteral("\\[\\[\\s*(\\d+)\\s*\\]\\]"));
    QString result;
    result.reserve(translated.size());
    int last = 0;
    auto match = token.globalMatch(translated);
    while (match.hasNext()) {
        const auto found = match.next();
        const int index = found.captured(1).toInt();
        result += translated.mid(last, found.capturedStart() - last);
        if (index >= 0 && index < m_entries.size()) {
            const Entry &entry = m_entries.at(index);
            result += useTranslation ? entry.translation : entry.term;
        } else {
            result += found.captured(0);
        }
        last = found.capturedEnd();
    }
    result += translated.mid(last);
    return result;
}

QStringList Glossary::usedTerms(const QString &masked) const {
    QStringList terms;
    static const QRegularExpression token(QStringLiteral("\\[\\[\\s*(\\d+)\\s*\\]\\]"));
    QSet<int> seen;
    auto match = token.globalMatch(masked);
    while (match.hasNext()) {
        const int index = match.next().captured(1).toInt();
        if (index < 0 || index >= m_entries.size() || seen.contains(index))
            continue;
        seen.insert(index);
        terms.append(m_entries.at(index).term);
    }
    return terms;
}
