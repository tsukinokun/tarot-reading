<h1 align="center">夜更けのタロット</h1>

<p align="center">灯りの下で、札に問いかける ― 夜更けの占い師の小部屋で遊ぶタロット占い</p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-20-blue.svg" alt="C++20">
  <a href="https://github.com/tsukinokun/TsukinoEngine"><img src="https://img.shields.io/badge/engine-TsukinoEngine-6A5ACD.svg" alt="Engine: TsukinoEngine"></a>
  <img src="https://img.shields.io/badge/renderer-bgfx-107C10.svg" alt="Renderer: bgfx">
  <img src="https://img.shields.io/badge/platform-Windows-0078D6.svg" alt="Platform: Windows">
  <img src="https://img.shields.io/badge/build-Premake5-orange.svg" alt="Build: Premake5">
  <a href="CREDITS.md"><img src="https://img.shields.io/badge/assets-Public%20Domain%20%2F%20OFL-8B6B3D.svg" alt="Assets: Public Domain / OFL"></a>
  <br>
  <a href="https://github.com/tsukinokun"><img src="https://img.shields.io/badge/GitHub-tsukinokun-181717?logo=github&logoColor=white" alt="GitHub: tsukinokun"></a>
  <a href="https://qiita.com/tsukino_"><img src="https://img.shields.io/badge/Qiita-tsukino__-55C500?logo=qiita&logoColor=white" alt="Qiita: tsukino_"></a>
</p>

<p align="center">
  <img src="Docs/images/demo.gif" width="640" alt="ケルトの十字で占う様子">
</p>

## 特徴

- **78 枚の札** ― 1910 年版ライダー・ウェイト・スミス版の絵柄。正位置と逆位置があります
- **7 種類の占い** ― 1 枚引きからケルト十字、ホロスコープまで
- **今日の一枚** ― 一日にひとつだけの札
- **カード図鑑** ― 78 枚を手に取って、意味を読めます
- **占いの記録** ― 過去の占いを見返せます
- **日本語 / English** ― 設定で切り替えられます
- **音楽** ― サティ、ドビュッシー、ショパンの静かな曲

<p align="center">
  <img src="Docs/images/title.gif" width="480" alt="タイトル画面で札を切る様子">
</p>

## 占いの種類

| 名前 | 枚数 | 内容 |
|---|:-:|---|
| ひとつの月 | 1 | 一枚の札に、いま必要な言葉を聞く |
| 三つの星 | 3 | 過ぎた日、いま、これからを並べて読む |
| 二つの道 | 5 | 迷っている二つの道の行く先を比べる |
| 六芒の星 | 7 | 二つの三角形で、恋や人との関わりを読む |
| 蹄の弧 | 7 | 七枚の弧で、悩みの成り行きを順に追う |
| ケルトの十字 | 10 | 十枚で、悩みの根から行く末までを深く読む |
| 十二の宮 | 13 | 十二の宮に一枚ずつと総合の一枚で、暮らしの全体を見渡す |

## 操作

| 画面 | 操作 | 動き |
|---|---|---|
| 占い | クリック | 札をめくる・手に取る・戻す |
| 図鑑 | 左クリック | 手に取る・戻す |
| 図鑑 | 右クリック | 逆さにする・逆さで手に取る |
| 記録 | 左クリック / ホイール | その日の札を見返す / 古い記録へ |
| タイトル | 卓の札をクリック | 札を切る・引き直す |
| 共通 | Esc | タイトルへ戻る |

## ビルド

Windows と Visual Studio 2022（「C++ によるデスクトップ開発」と「C++ CMake tools」）が必要です。

```bat
git clone --recursive https://github.com/tsukinokun/tarot-reading.git
cd tarot-reading
build.bat Release
bin\Release\Tarot.exe
```

`build.bat` は、成功すると何も表示しません。引数を省くと Debug になります。

<details>
<summary>開発用の起動引数</summary>

| 引数 | 動き |
|---|---|
| `--spread=<名前>` | その占いから始める（`one` `three` `twochoice` `hexagram` `horseshoe` `celtic` `horoscope`） |
| `--daily` / `--gallery` / `--history` / `--options` | その画面から始める |
| `--auto-flip` | 札を自動でめくる（記録には残さない） |
| `--lang=ja` / `--lang=en` | 言語を選ぶ |
| `--check-assets` | 素材が揃っているか調べて終了する |

</details>

## クレジット

カードの絵と音楽はパブリックドメイン、書体は SIL Open Font License です。出典は [CREDITS.md](CREDITS.md) にまとめています。

## 作者

**tsukino** ― このゲームと、ゲームエンジン [TsukinoEngine](https://github.com/tsukinokun/TsukinoEngine) を作っています。

- GitHub：[tsukinokun](https://github.com/tsukinokun) ― ほかの作品やソースコードはこちら
- Qiita：[tsukino_](https://qiita.com/tsukino_) ― 技術記事はこちら
