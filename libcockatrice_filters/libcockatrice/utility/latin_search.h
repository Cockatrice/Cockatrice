#pragma once

#include <QChar>
#include <QString>

// Produce a comparison form for Latin text without changing the original text
// used for display or editing. Compatibility decomposition removes most Latin
// diacritics; the explicit mappings cover letters that Unicode does not
// decompose to ASCII.
inline QString latinSearchForm(const QString &text)
{
    const QString decomposed = text.toLower();
    QString result;
    result.reserve(decomposed.size());

    for (const QChar c : decomposed) {
        const ushort value = c.unicode();
        const char *replacement = nullptr;
        switch (value) {
            case 0x00e0: case 0x00e1: case 0x00e2: case 0x00e3: case 0x00e4: case 0x00e5:
            case 0x0101: case 0x0103: case 0x0105: case 0x01ce: case 0x01df: case 0x01e1:
            case 0x01fb: case 0x0201: case 0x0203: replacement = "a"; break;
            case 0x00e6: replacement = "ae"; break;
            case 0x00e7: case 0x0107: case 0x0109: case 0x010b: case 0x010d: replacement = "c"; break;
            case 0x010f: case 0x0111: replacement = "d"; break;
            case 0x01c4: case 0x01c5: case 0x01c6: replacement = "dz"; break;
            case 0x00e8: case 0x00e9: case 0x00ea: case 0x00eb: case 0x0113: case 0x0115:
            case 0x0117: case 0x0119: case 0x011b: case 0x0205: case 0x0207: replacement = "e"; break;
            case 0x011d: case 0x011f: case 0x0121: case 0x0123: replacement = "g"; break;
            case 0x0125: case 0x0127: replacement = "h"; break;
            case 0x00ec: case 0x00ed: case 0x00ee: case 0x00ef: case 0x0129: case 0x012b:
            case 0x012d: case 0x012f: case 0x0131: case 0x01d0: replacement = "i"; break;
            case 0x0135: replacement = "j"; break;
            case 0x0137: case 0x0138: replacement = "k"; break;
            case 0x013a: case 0x013c: case 0x013e: case 0x0140: case 0x0142: replacement = "l"; break;
            case 0x00f1: case 0x0144: case 0x0146: case 0x0148: case 0x0149: case 0x014b: replacement = "n"; break;
            case 0x00f2: case 0x00f3: case 0x00f4: case 0x00f5: case 0x00f6: case 0x00f8:
            case 0x014d: case 0x014f: case 0x0151: case 0x01d2: case 0x01eb: case 0x01ed:
            case 0x01ff: case 0x020d: case 0x020f: replacement = "o"; break;
            case 0x0153: replacement = "oe"; break;
            case 0x0155: case 0x0157: case 0x0159: replacement = "r"; break;
            case 0x015b: case 0x015d: case 0x015f: case 0x0161: case 0x017f: replacement = "s"; break;
            case 0x00df: replacement = "ss"; break;
            case 0x0163: case 0x0165: case 0x0167: replacement = "t"; break;
            case 0x00f9: case 0x00fa: case 0x00fb: case 0x00fc: case 0x0169: case 0x016b:
            case 0x016d: case 0x016f: case 0x0171: case 0x0173: case 0x01d4: case 0x01d6:
            case 0x01d8: case 0x01da: case 0x01dc: replacement = "u"; break;
            case 0x00fd: case 0x00ff: case 0x0177: case 0x0233: replacement = "y"; break;
            case 0x017a: case 0x017c: case 0x017e: replacement = "z"; break;
            case 0x00f0: replacement = "dh"; break;
            case 0x00fe: replacement = "th"; break;
            default: break;
        }

        if (replacement) {
            result += QLatin1String(replacement);
            continue;
        }

        const auto category = c.category();
        if (category == QChar::Mark_NonSpacing || category == QChar::Mark_SpacingCombining ||
            category == QChar::Mark_Enclosing) {
            continue;
        }

        // Also handle precomposed Latin letters outside the explicit mapping
        // table and canonically equivalent decomposed input.
        const QString normalizedChar = QString(c).normalized(QString::NormalizationForm_KD);
        if (normalizedChar.size() == 1 && normalizedChar[0] == c) {
            result += c;
            continue;
        }
        for (const QChar decomposedChar : normalizedChar) {
            const auto category = decomposedChar.category();
            if (category != QChar::Mark_NonSpacing && category != QChar::Mark_SpacingCombining &&
                category != QChar::Mark_Enclosing) {
                result += decomposedChar;
            }
        }
    }
    return result;
}
