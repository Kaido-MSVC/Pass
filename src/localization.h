#pragma once
#include <QString>
#include <QStringList>
#include <array>
#include <algorithm>
namespace pass {
// Match Windows UI preferences in order; retain the three existing translations.
inline QString preferredUiLanguage(const QStringList& uiLanguages) {
    for (QString tag : uiLanguages) {
        tag.replace('_', '-');
        const QString language = tag.section('-', 0, 0).toLower();
        if (language == "zh") return QStringLiteral("zh-TW");
        if (language == "ja") return QStringLiteral("ja");
        if (language == "en") return QStringLiteral("en");
    }
    return QStringLiteral("en"); // No supported system preference.
}
inline int uiLanguage = 0; // Accessed only on the GUI thread.
inline QString uiText(const QString& source) {
    if (uiLanguage == 0) return source;
    static const std::array<QString,3> catalog[] = {
    {QStringLiteral("演算法"),QStringLiteral("Algorithm"),QStringLiteral("アルゴリズム")},
    {QStringLiteral("語言"),QStringLiteral("Language"),QStringLiteral("言語")},
    {QStringLiteral("外觀"),QStringLiteral("Appearance"),QStringLiteral("外観")},
    {QStringLiteral("說明"),QStringLiteral("Help"),QStringLiteral("ヘルプ")},
    {QStringLiteral("關於 Pass-SSL"),QStringLiteral("About Pass-SSL"),QStringLiteral("Pass-SSL について")},
    {QStringLiteral("跟隨 Windows"),QStringLiteral("Follow Windows"),QStringLiteral("Windows に合わせる")},
    {QStringLiteral("淺色"),QStringLiteral("Light"),QStringLiteral("ライト")},
    {QStringLiteral("深色"),QStringLiteral("Dark"),QStringLiteral("ダーク")},
    {QStringLiteral("目前演算法：%1"),QStringLiteral("Current algorithm: %1"),QStringLiteral("現在のアルゴリズム：%1")},

    {QStringLiteral("CTR-DRBG：AES-256-CTR，啟用 DF；以作業系統熵播種。密碼熵取決於規則。"),QStringLiteral("CTR-DRBG: AES-256-CTR with DF; seeded by OS entropy. Password entropy depends on the rules."),QStringLiteral("CTR-DRBG：DF有効のAES-256-CTR。OSのエントロピーでシード。パスワードのエントロピーはルールに依存。")},
    {QStringLiteral("HASH-DRBG：SHA-256 雜湊；以作業系統熵播種。密碼熵取決於規則。"),QStringLiteral("HASH-DRBG: SHA-256; seeded by OS entropy. Password entropy depends on the rules."),QStringLiteral("HASH-DRBG：SHA-256。OSのエントロピーでシード。パスワードのエントロピーはルールに依存。")},
    {QStringLiteral("HMAC-DRBG：HMAC-SHA-256；以作業系統熵播種。密碼熵取決於規則。"),QStringLiteral("HMAC-DRBG: HMAC-SHA-256; seeded by OS entropy. Password entropy depends on the rules."),QStringLiteral("HMAC-DRBG：HMAC-SHA-256。OSのエントロピーでシード。パスワードのエントロピーはルールに依存。")},
    {QStringLiteral("無法複製；剪貼簿目前無法存取。"),QStringLiteral("Copy failed; clipboard is currently unavailable."),QStringLiteral("コピーできません。クリップボードにアクセスできません。")},
    {QStringLiteral("安全密碼產生器"), QStringLiteral("Password Generator"), QStringLiteral("パスワード生成")},
    {QStringLiteral("關於 Qt"), QStringLiteral("About Qt"), QStringLiteral("Qt について")},
    {QStringLiteral("作者：%1"), QStringLiteral("Author: %1"), QStringLiteral("作者：%1")},
    {QStringLiteral("第三方元件：Qt（LGPLv3）、OpenSSL（Apache License 2.0）、zxcvbn-c（MIT）、EFF Long Wordlist（CC BY 4.0）。"), QStringLiteral("Third-party components: Qt (LGPLv3), OpenSSL (Apache License 2.0), zxcvbn-c (MIT), EFF Long Wordlist (CC BY 4.0)."), QStringLiteral("サードパーティ製コンポーネント：Qt（LGPLv3）、OpenSSL（Apache License 2.0）、zxcvbn-c（MIT）、EFF Long Wordlist（CC BY 4.0）。")},
    {QStringLiteral("完整授權條款見程式目錄的 LICENSE.txt、THIRD_PARTY_NOTICES.md 與 LICENSES 資料夾。"), QStringLiteral("Full license terms are in LICENSE.txt, THIRD_PARTY_NOTICES.md and the LICENSES folder next to the program."), QStringLiteral("ライセンス全文はプログラムフォルダーの LICENSE.txt、THIRD_PARTY_NOTICES.md、LICENSES フォルダーを参照してください。")},
    {QStringLiteral("為每個帳號，產生獨一無二的密碼"), QStringLiteral("Create a unique password for every account"), QStringLiteral("アカウントごとに固有のパスワードを生成")},
    {QStringLiteral("OpenSSL 4.1.1 · 本機離線運作 · 不儲存密碼"), QStringLiteral("OpenSSL 4.1.1 · Offline · No password storage"), QStringLiteral("OpenSSL 4.1.1 · オフライン · パスワードを保存しません")},
    {QStringLiteral("產生規則"), QStringLiteral("Generation rules"), QStringLiteral("生成ルール")},
    {QStringLiteral("亂數演算法"), QStringLiteral("Random algorithm"), QStringLiteral("乱数アルゴリズム")},
    {QStringLiteral("無效設定，請選擇演算法"), QStringLiteral("Invalid setting; select an algorithm"), QStringLiteral("無効な設定です。アルゴリズムを選択してください")},
    {QStringLiteral("隨機字元密碼"), QStringLiteral("Random character password"), QStringLiteral("ランダム文字パスワード")},
    {QStringLiteral("隨機單詞密碼"), QStringLiteral("Random word passphrase"), QStringLiteral("ランダム単語パスフレーズ")},
    {QStringLiteral("密碼長度"), QStringLiteral("Password length"), QStringLiteral("パスワードの長さ")},
    {QStringLiteral("產生數量"), QStringLiteral("Batch size"), QStringLiteral("生成数")},
    {QStringLiteral("啟用字元類型"), QStringLiteral("Character types"), QStringLiteral("文字の種類")},
    {QStringLiteral("最低數量"), QStringLiteral("Minimum count"), QStringLiteral("最小数")},
    {QStringLiteral("大寫字母  A–Z"), QStringLiteral("Uppercase  A–Z"), QStringLiteral("大文字  A–Z")},
    {QStringLiteral("小寫字母  a–z"), QStringLiteral("Lowercase  a–z"), QStringLiteral("小文字  a–z")},
    {QStringLiteral("數字  0–9"), QStringLiteral("Digits  0–9"), QStringLiteral("数字  0–9")},
    {QStringLiteral("符號  !@#$…"), QStringLiteral("Symbols  !@#$…"), QStringLiteral("記号  !@#$…")},
    {QStringLiteral("排除易混淆字元  I l 1 O 0 o |"), QStringLiteral("Exclude ambiguous characters  I l 1 O 0 o |"), QStringLiteral("紛らわしい文字を除外  I l 1 O 0 o |")},
    {QStringLiteral("加入字元池，例如：~<>"), QStringLiteral("Add characters, e.g. ~<>"), QStringLiteral("文字を追加（例：~<>）")},
    {QStringLiteral("不要出現的字元"), QStringLiteral("Characters to exclude"), QStringLiteral("除外する文字")},
    {QStringLiteral("自訂字元"), QStringLiteral("Custom characters"), QStringLiteral("追加する文字")},
    {QStringLiteral("排除字元"), QStringLiteral("Excluded characters"), QStringLiteral("除外する文字")},
    {QStringLiteral("自訂字元會加入字元池；關閉全部類型即可只用自訂字元。限可見 ASCII；每類最低數量 0–8。"), QStringLiteral("Custom characters join the pool. Disable all types to use only custom characters. Visible ASCII; minimum 0–8 per type."), QStringLiteral("追加文字は文字集合に含まれます。全種類を無効にすると追加文字のみ使用します。可視 ASCII、各種類の最小数は 0–8。")},
    {QStringLiteral("EFF Long Wordlist · 7,776 詞 · 離線"), QStringLiteral("EFF Long Wordlist · 7,776 words · Offline"), QStringLiteral("EFF Long Wordlist · 7,776 単語 · オフライン")},
    {QStringLiteral("連字號  -"), QStringLiteral("Hyphen  -"), QStringLiteral("ハイフン  -")},
    {QStringLiteral("底線  _"), QStringLiteral("Underscore  _"), QStringLiteral("アンダースコア  _")},
    {QStringLiteral("空白"), QStringLiteral("Space"), QStringLiteral("空白")},
    {QStringLiteral("單詞數量"), QStringLiteral("Word count"), QStringLiteral("単語数")},
    {QStringLiteral("分隔符號"), QStringLiteral("Separator"), QStringLiteral("区切り文字")},
    {QStringLiteral("預設 6 詞；保留官方英文小寫，允許重複單詞。請先確認網站接受的字元與長度，勿截斷產生結果。"), QStringLiteral("Default: 6 words. Official lowercase English words; repeats allowed. Check the site's limits and do not truncate results."), QStringLiteral("既定は6単語。公式の英語小文字を使用し、重複を許可します。サイトの制限を確認し、結果を切り詰めないでください。")},
    {QStringLiteral("產生密碼"), QStringLiteral("Generate"), QStringLiteral("生成")},
    {QStringLiteral("取消產生"), QStringLiteral("Cancel"), QStringLiteral("キャンセル")},
    {QStringLiteral("產生結果"), QStringLiteral("Results"), QStringLiteral("生成結果")},
    {QStringLiteral("按下「產生密碼」開始"), QStringLiteral("Press Generate to start"), QStringLiteral("「生成」を押して開始")},
    {QStringLiteral("顯示密碼"), QStringLiteral("Reveal passwords"), QStringLiteral("パスワードを表示")},
    {QStringLiteral("複製後 30 秒清除剪貼簿"), QStringLiteral("Clear clipboard 30 seconds after copy"), QStringLiteral("コピー後30秒でクリップボードを消去")},
    {QStringLiteral("僅在程式開啟時自動清除；關閉後保留剪貼簿供貼上。"), QStringLiteral("Auto-clear runs while the app is open. Closing keeps the clipboard available for pasting."), QStringLiteral("自動消去はアプリの起動中のみ動作します。終了後も貼り付けできます。")},
    {QStringLiteral("複製全部"), QStringLiteral("Copy all"), QStringLiteral("すべてコピー")},
    {QStringLiteral("複製單筆"), QStringLiteral("Copy one"), QStringLiteral("1件をコピー")},
    {QStringLiteral("第 %1 筆"), QStringLiteral("Result %1"), QStringLiteral("%1 件目")},
    {QStringLiteral("要複製的筆數"), QStringLiteral("Result to copy"), QStringLiteral("コピーする結果の番号")},
    {QStringLiteral("清除結果"),QStringLiteral("Clear results"), QStringLiteral("結果を消去")},
    {QStringLiteral("密碼強度檢查"), QStringLiteral("Password strength check"), QStringLiteral("パスワード強度の確認")},
    {QStringLiteral("單詞密碼格式檢查"), QStringLiteral("Passphrase format check"), QStringLiteral("パスフレーズ形式の確認")},
    {QStringLiteral("輸入密碼，或使用第一筆產生結果"), QStringLiteral("Enter a password or use the first result"), QStringLiteral("パスワードを入力、または最初の生成結果を使用")},
    {QStringLiteral("已複製。"), QStringLiteral("Copied."), QStringLiteral("コピーしました。")},
    {QStringLiteral("已複製；%1 秒後安全清除。"), QStringLiteral("Copied; safe clear in %1 seconds."), QStringLiteral("コピーしました。%1秒後に安全に消去します。")},
    {QStringLiteral("剪貼簿已安全清除。"), QStringLiteral("Clipboard cleared safely."), QStringLiteral("クリップボードを安全に消去しました。")},
    {QStringLiteral("剪貼簿已由其他複製取代。"), QStringLiteral("Clipboard replaced by a later copy."), QStringLiteral("クリップボードは後のコピーで置き換えられました。")},
    {QStringLiteral("已複製；不會自動清除。"), QStringLiteral("Copied; will not be cleared automatically."), QStringLiteral("コピーしました。自動では消去されません。")},
    {QStringLiteral("這次複製失敗；剪貼簿仍是前一次複製的內容，會照原定時間清除。"), QStringLiteral("This copy failed; the clipboard still holds the earlier copy, which will be cleared as scheduled."), QStringLiteral("今回のコピーは失敗しました。クリップボードには前回の内容が残っており、予定どおり消去されます。")},
    {QStringLiteral("剪貼簿使用中，正在重試清除…"), QStringLiteral("Clipboard in use; retrying to clear it…"), QStringLiteral("クリップボードは使用中です。消去を再試行しています…")},
    {QStringLiteral("無法清除剪貼簿；密碼可能仍在剪貼簿，請自行清除。"), QStringLiteral("Could not clear the clipboard; the password may still be there. Please clear it yourself."), QStringLiteral("クリップボードを消去できません。パスワードが残っている可能性があります。手動で消去してください。")},
    {QStringLiteral("第一筆長度：%1 字元"), QStringLiteral("First result: %1 characters"), QStringLiteral("最初の結果：%1文字")},
    {QStringLiteral("規則可用；EFF 建議至少使用 6 個單詞。"), QStringLiteral("Valid rules; EFF recommends at least 6 words."), QStringLiteral("有効なルールです。EFFは6単語以上を推奨しています。")},
    {QStringLiteral("規則可用；密碼以安全亂數均勻取樣。"), QStringLiteral("Valid rules; passwords use uniform secure random sampling."), QStringLiteral("有効なルールです。安全な乱数で一様に抽出します。")},
    {QStringLiteral("請先修正產生規則。"), QStringLiteral("Please correct the generation rules."), QStringLiteral("生成ルールを修正してください。")},
    {QStringLiteral("產生規則熵：約 %1 bits（分隔符不增加熵）"), QStringLiteral("Rule entropy: about %1 bits (separator adds no entropy)"), QStringLiteral("ルールのエントロピー：約%1ビット（区切り文字は加算されません）")},
    {QStringLiteral("有效組合熵：約 %1 bits（依目前產生規則）"), QStringLiteral("Valid combination entropy: about %1 bits (current rules)"), QStringLiteral("有効な組合せのエントロピー：約%1ビット（現在のルール）")},
    {QStringLiteral("每個單詞獨立均勻抽樣，允許重複。手動輸入的片語不視為隨機產生。"), QStringLiteral("Words are sampled independently and uniformly; repeats allowed. Manually entered phrases are not assumed random."), QStringLiteral("各単語を独立かつ一様に抽出し、重複を許可します。手入力のフレーズをランダムとはみなしません。")},
    {QStringLiteral("符合目前詞表、詞數與分隔格式"), QStringLiteral("Matches the wordlist, count and separator"), QStringLiteral("単語リスト、単語数、区切り形式に一致")},
    {QStringLiteral("不符合目前詞表、詞數或分隔格式"), QStringLiteral("Does not match the wordlist, count or separator"), QStringLiteral("単語リスト、単語数、区切り形式に不一致")},
    {QStringLiteral("符合目前產生規則"), QStringLiteral("Matches the current rules"), QStringLiteral("現在のルールに一致")},
    {QStringLiteral("不符合目前產生規則（長度／字元／最低數量）"), QStringLiteral("Does not match current rules (length / characters / minimums)"), QStringLiteral("現在のルールに不一致（長さ／文字／最小数）")},
    {QStringLiteral("已儲存的亂數演算法無效，請明確選擇演算法。"), QStringLiteral("Saved random algorithm is invalid; select an algorithm explicitly."), QStringLiteral("保存された乱数アルゴリズムは無効です。明示的に選択してください。")},
    {QStringLiteral("無法啟動背景工作。"), QStringLiteral("Cannot start the background task."), QStringLiteral("バックグラウンド処理を開始できません。")},
    {QStringLiteral("安全亂數服務仍在處理先前工作，請稍後重試。"), QStringLiteral("Secure random service is finishing the previous task; retry later."), QStringLiteral("安全な乱数サービスは前の処理を終了中です。後で再試行してください。")},
    {QStringLiteral("正在產生…"), QStringLiteral("Generating…"), QStringLiteral("生成中…")},
    {QStringLiteral("已取消；不會顯示本次結果。"), QStringLiteral("Cancelled; results will not be displayed."), QStringLiteral("キャンセルしました。今回の結果は表示されません。")},
    {QStringLiteral("等待安全亂數服務逾時，已停止接收結果。"), QStringLiteral("Secure random service timed out; results will no longer be accepted."), QStringLiteral("安全な乱数サービスがタイムアウトしました。結果の受け取りを停止しました。")},
    {QStringLiteral("長度必須介於 4 到 128。"), QStringLiteral("Length must be between 4 and 128."), QStringLiteral("長さは4から128の範囲で指定してください。")},
    {QStringLiteral("自訂及排除字元限可見 ASCII 字元，不含空白。"), QStringLiteral("Custom and excluded characters must be visible ASCII, without spaces."), QStringLiteral("追加・除外文字は空白を除く可視ASCII文字にしてください。")},
    {QStringLiteral("每類最低數量必須介於 0 到 8。"), QStringLiteral("Minimum per type must be between 0 and 8."), QStringLiteral("各種類の最小数は0から8です。")},
    {QStringLiteral("某類字元已全部被排除，無法滿足最低數量。"), QStringLiteral("A character type is fully excluded; its minimum cannot be met."), QStringLiteral("ある種類の文字がすべて除外され、最小数を満たせません。")},
    {QStringLiteral("各類最低數量總和不可超過密碼長度。"), QStringLiteral("The sum of minimum counts must not exceed password length."), QStringLiteral("最小数の合計はパスワードの長さを超えられません。")},
    {QStringLiteral("請保留至少兩個不同的可用字元。"), QStringLiteral("Keep at least two distinct available characters."), QStringLiteral("使用可能な異なる文字を2つ以上残してください。")},
    {QStringLiteral("目前規則的有效組合比例太低；請增加長度、降低最低數量或調整字元池。"), QStringLiteral("Too few combinations satisfy the rules; increase length, lower minimums or change the pool."), QStringLiteral("条件を満たす組合せが少なすぎます。長さ、最小数、文字集合を調整してください。")},
    {QStringLiteral("尚未評估"), QStringLiteral("Not evaluated"), QStringLiteral("未評価")},
    {QStringLiteral("強度檢查最多支援 128 個字元。"), QStringLiteral("Strength check supports up to 128 characters."), QStringLiteral("強度の確認は128文字までです。")},
    {QStringLiteral("包含鍵盤相鄰路徑（含大小寫或 Shift 變化）。"), QStringLiteral("Contains adjacent keyboard paths (including case or Shift changes)."), QStringLiteral("隣接キーのパターンを含みます（大文字・小文字やShiftの変更を含む）。")},
    {QStringLiteral("包含常見弱密碼詞或其替換形式。"), QStringLiteral("Contains common weak password words or substitutions."), QStringLiteral("よくある弱いパスワードの単語や置換を含みます。")},
    {QStringLiteral("離線啟發式分數，非精確熵或安全保證；未查詢外洩資料庫，無法判定亂數來源。"), QStringLiteral("Offline heuristic score, not exact entropy or a safety guarantee; no breach database check or random-source verification."), QStringLiteral("オフラインの経験則スコアです。正確なエントロピーや安全性の保証ではなく、漏洩データ照合や乱数の出所の確認は行いません。")},
    {QStringLiteral("尚未輸入"), QStringLiteral("No input"), QStringLiteral("未入力")},
    {QStringLiteral("包含常見密碼或鍵盤模式。"), QStringLiteral("Contains a common password or keyboard pattern."), QStringLiteral("よくあるパスワードまたはキーボード配列パターンを含みます。")},
    {QStringLiteral("包含重複或連續字元。"), QStringLiteral("Contains repeated or sequential characters."), QStringLiteral("繰り返しまたは連続する文字を含みます。")},
    {QStringLiteral("字元重複比例偏高。"), QStringLiteral("High proportion of repeated characters."), QStringLiteral("文字の重複割合が高いです。")},
    {QStringLiteral("建議增加長度至至少 16 個字元。"), QStringLiteral("Consider increasing length to at least 16 characters."), QStringLiteral("16文字以上にすることを推奨します。")},
    {QStringLiteral("弱"), QStringLiteral("Weak"), QStringLiteral("弱い")},
    {QStringLiteral("普通"), QStringLiteral("Fair"), QStringLiteral("普通")},
    {QStringLiteral("強"), QStringLiteral("Strong"), QStringLiteral("強い")},
    {QStringLiteral("很強"), QStringLiteral("Very strong"), QStringLiteral("非常に強い")},
    {QStringLiteral("這是離線啟發式估計，未查詢外洩密碼資料庫，也不代表實際破解時間。"), QStringLiteral("Offline heuristic estimate; no breached-password database is checked and this is not a cracking-time prediction."), QStringLiteral("オフラインの経験則による推定です。漏洩データベースの照合や解読時間の予測ではありません。")},
    {QStringLiteral("單詞數必須介於 4 到 12。"), QStringLiteral("Word count must be between 4 and 12."), QStringLiteral("単語数は4から12の範囲です。")},
    {QStringLiteral("分隔符必須為連字號、底線或空白。"), QStringLiteral("Separator must be a hyphen, underscore or space."), QStringLiteral("区切り文字はハイフン、アンダースコア、空白です。")},
    {QStringLiteral("無法載入 EFF 詞表；單詞模式已停用。"), QStringLiteral("Cannot load the EFF wordlist; word mode is disabled."), QStringLiteral("EFF単語リストを読み込めません。単語モードは無効です。")},
    {QStringLiteral("EFF 詞表格式無效。"), QStringLiteral("Invalid EFF wordlist format."), QStringLiteral("EFF単語リストの形式が無効です。")},
    {QStringLiteral("EFF 詞表有重複單詞。"), QStringLiteral("Duplicate words in the EFF wordlist."), QStringLiteral("EFF単語リストに重複があります。")},
    {QStringLiteral("EFF 詞表編碼或順序無效。"), QStringLiteral("Invalid EFF wordlist encoding or order."), QStringLiteral("EFF単語リストの文字コードまたは順序が無効です。")},
    {QStringLiteral("EFF 詞表單詞數無效。"), QStringLiteral("Invalid EFF word count."), QStringLiteral("EFF単語リストの単語数が無効です。")},
    {QStringLiteral("EFF 詞表完整性檢查失敗；單詞模式已停用。"), QStringLiteral("EFF wordlist integrity check failed; word mode is disabled."), QStringLiteral("EFF単語リストの整合性検証に失敗。単語モードは無効です。")},
    {QStringLiteral("產生失敗，已停止。"), QStringLiteral("Generation failed and stopped."), QStringLiteral("生成に失敗し、停止しました。")},
    {QStringLiteral("OpenSSL 安全亂數服務失敗，已停止產生。"), QStringLiteral("OpenSSL secure random service failed; generation stopped."), QStringLiteral("OpenSSLの安全な乱数サービスに失敗。生成を停止しました。")},
    {QStringLiteral("已取消產生。"), QStringLiteral("Generation cancelled."), QStringLiteral("生成をキャンセルしました。")},
    {QStringLiteral("已取消或等待逾時。"), QStringLiteral("Cancelled or timed out."), QStringLiteral("キャンセルまたはタイムアウトしました。")},
    {QStringLiteral("亂數取樣範圍無效。"), QStringLiteral("Invalid random sampling range."), QStringLiteral("乱数の抽出範囲が無効です。")},
    {QStringLiteral("安全亂數拒絕取樣次數已達上限，已停止產生。"), QStringLiteral("Random rejection sampling limit reached; generation stopped."), QStringLiteral("乱数の棄却抽出上限に達したため生成を停止しました。")},
    {QStringLiteral("規則重試次數已達上限，請調整規則。"), QStringLiteral("Rule retry limit reached; adjust the rules."), QStringLiteral("ルールの試行上限に達しました。ルールを調整してください。")},
    {QStringLiteral("產生數量必須介於 1 到 100。"), QStringLiteral("Batch size must be between 1 and 100."), QStringLiteral("生成数は1から100です。")},
    {QStringLiteral("批次容量無效。"), QStringLiteral("Invalid batch capacity."), QStringLiteral("一括生成の容量が無効です。")},
    {QStringLiteral("語言"), QStringLiteral("Language"), QStringLiteral("言語")},
    {QStringLiteral("CTR：使用 AES-256-CTR；HASH：使用 SHA-256 雜湊；HMAC：使用 HMAC-SHA-256。三者均由作業系統熵播種，無安全性排名；密碼熵取決於產生規則。"), QStringLiteral("CTR uses AES-256-CTR; HASH uses SHA-256; HMAC uses HMAC-SHA-256. All use OS entropy, without a security ranking. Password entropy depends on the rules."), QStringLiteral("CTRはAES-256-CTR、HASHはSHA-256、HMACはHMAC-SHA-256を使用。すべてOSのエントロピーでシードされ、安全性の順位はありません。パスワードのエントロピーはルールに依存します。")},
    {QStringLiteral("偏好保存失敗；本次選擇仍有效。"), QStringLiteral("Could not save preferences; the current selection remains active."), QStringLiteral("設定を保存できませんでした。現在の選択は有効です。")},
    };
    // Longest source first so short strength labels cannot alter sentences.
    static const auto ordered = [] {
        std::vector<const std::array<QString,3>*> result;
        for (const auto& row : catalog) result.push_back(&row);
        std::sort(result.begin(), result.end(), [](auto a, auto b){return (*a)[0].size() > (*b)[0].size();});
        return result;
    }();
    for (const auto* row : ordered) if(source == (*row)[0]) return (*row)[uiLanguage];
    QString result = source;
    for (const auto* row : ordered) if((*row)[0].size()>3) result.replace((*row)[0],(*row)[uiLanguage]);
    return result;
}
}
