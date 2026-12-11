#!/bin/bash
# 作業ツリーをコミットして push する。ROM が一致しないときは何もせずに止まる。
#
# Usage:
#   tools/git_push.sh "Entity56DC のレイアウトを埋める"
#   tools/git_push.sh          # メッセージ省略時は差分が一番大きいファイル名
#
#   CLEAN=1 tools/git_push.sh "..."   # 変更内容によらず clean-code してから確かめる
#   CLEAN_EVERY=20 CLEAN_HOURS=24       # 定期的な clean の間隔 (既定値)
#
# 一致確認は変更内容によらず必ず行う。ビルドに影響しうるかを判断するコストのほうがビルドより高く、しかもその判断こそが外れるため (見ていないヘッダ、data/*.inc まで届いたリネーム、前から残っていた編集)。
# ふだんは差分ビルドで確かめる。ヘッダーと INCFUNC の .inc は scaninc の .d で, Makefile とコンパイラは Makefile の依存で追えている (GNU Make 4.2 以降は秒未満の更新も見分ける)。
# ビルドの仕組みそのものの変更 (Makefile, *.mk, tools/ 以下) を含むときだけ, 古いオブジェクトがありもしない一致を報告しないよう clean-code を挟む。この判定はファイル名だけで機械的に行う。
# 念のため, 前回の clean から CLEAN_EVERY 回差分ビルドで確かめたか CLEAN_HOURS 時間たったときも clean する。
# 記録は build/rmz3/.git_push_clean に「clean した時刻 (epoch 秒) その後の差分ビルドの回数」で置く。build/ の中なので, 手で make clean-code したときも消えて次は clean になる。

set -eu

cd "$(git rev-parse --show-toplevel)"

jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
# 発熱を抑えるため並列数はコア数の半分にする (1 未満にはしない)
jobs=$(( jobs / 2 > 0 ? jobs / 2 : 1 ))

if [ -z "$(git status --porcelain)" ]; then
  echo "コミットするものがありません"
  exit 1
fi

git status --porcelain

# ROM 一致確認
stamp=build/rmz3/.git_push_clean
clean_every=${CLEAN_EVERY:-20}
clean_hours=${CLEAN_HOURS:-24}
now=$(date +%s)
last_clean=0
since_clean=0
if [ -f "$stamp" ]; then
  read -r last_clean since_clean <"$stamp" || true
fi

# 名前の変更 (R  old -> new) は両方の名前で調べる
changed=$(git status --porcelain -uall | cut -c4- | awk '{ n = split($0, a, " -> "); for (i = 1; i <= n; i++) print a[i] }')
reason=""
if [ "${CLEAN:-0}" = 1 ]; then
  reason="CLEAN=1"
elif grep -qE '^(Makefile|[^/]+\.mk)$|^tools/' <<<"$changed"; then
  reason="ビルドの仕組み (Makefile, *.mk, tools/) の変更を含む"
elif [ ! -f "$stamp" ]; then
  reason="前回の clean の記録が無い"
elif [ "$since_clean" -ge "$clean_every" ]; then
  reason="前回の clean から差分ビルドで $since_clean 回確かめた"
elif [ $((now - last_clean)) -ge $((clean_hours * 3600)) ]; then
  reason="前回の clean から $(((now - last_clean) / 3600)) 時間たった"
fi

if [ -n "$reason" ]; then
  echo "--- make clean-code && make compare -j$jobs ($reason)"
  make clean-code >/dev/null
else
  echo "--- make compare -j$jobs (前回の clean から $((since_clean + 1)) 回目の差分ビルド)"
fi
if ! out=$(make compare -j"$jobs" 2>&1) || ! grep -qx 'rmz3\.gba: OK' <<<"$out"; then
  echo "$out" | tail -20
  echo "ROM が一致しないのでコミットしませんでした" >&2
  exit 1
fi
echo "rmz3.gba: OK"
if [ -n "$reason" ]; then
  echo "$now 0" >"$stamp"
else
  echo "$last_clean $((since_clean + 1))" >"$stamp"
fi

# build/ tmp/ expected/ は .gitignore 済みなので -A で足りる
git add -A

if git diff --cached --quiet; then
  echo "ステージされた変更がありません" >&2
  exit 1
fi

# メッセージ省略時は追加+削除の行数が最大のファイル名
msg="${1:-}"
if [ -z "$msg" ]; then
  msg=$(git diff --cached --numstat |
    awk '{ a = ($1 == "-") ? 0 : $1; d = ($2 == "-") ? 0 : $2
           if (a + d >= max) { max = a + d; f = $NF } }
         END { print f }')
  msg=$(basename "$msg")
  echo "メッセージ未指定のため \"$msg\" を使います"
fi

# git commit の直前のフックはこのスクリプト経由だと発火しないので自分で呼ぶ
tools/clang_format_staged.sh >/dev/null 2>&1 || true

git commit -q -m "$msg"
git push
git log --oneline -1
