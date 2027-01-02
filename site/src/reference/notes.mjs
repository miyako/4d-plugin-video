// What the command reference says beyond commands.json: behaviour (read from Video/src) and one example per command.
// sync-content.mjs stops the build when a command has no entry here, or an entry has no command.
// check_examples.py compiles every example in 4D. $a is a token, $e an error code; $path is a file.

/** Parameters, by name; "VID COMMAND/name" overrides. */
export const params = {
  area: { en: 'Token of a form area or offscreen session.', ja: 'フォームエリアまたはオフスクリーンセッションのトークン。' },
  source: { en: 'Absolute path, or `http(s)` address.', ja: '絶対パス、または `http(s)` アドレス。' },
  options: { en: 'Any of the [options](#options) below.', ja: '下記の[オプション](#options)。' },
  rate: { en: 'Speed from 0.25 to 4, or negative for reverse.', ja: '0.25 から 4 の速度。負の値は逆再生。' },
  seconds: { en: 'Target time in seconds.', ja: '移動先の時間 (秒)。' },
  tolerance: { en: 'How far off the result may be, in seconds. 0 or omitted: exact.', ja: '許容する誤差 (秒)。0 または省略で正確。' },
  frames: { en: 'Number of frames; negative goes back. Not 0.', ja: 'フレーム数。負の値で戻る。0 は不可。' },
  loop: { en: 'True to repeat.', ja: 'True で繰り返す。' },
  start: { en: 'First second of the range.', ja: '範囲の開始 (秒)。' },
  end: { en: 'End of the range, not included.', ja: '範囲の終わり (秒)。この時点は含まない。' },
  volume: { en: '0 (silent) to 1 (full).', ja: '0 (無音) から 1 (最大)。' },
  muted: { en: 'True to mute.', ja: 'True で消音。' },
  mode: { en: 'A `VID display` constant.', ja: '`VID display` 定数。' },
  color: { en: '`0x00RRGGBB`.', ja: '`0x00RRGGBB`。' },
  fullscreen: { en: 'True to enter, False to leave.', ja: 'True で開始、False で終了。' },
  type: { en: 'A `VID track` constant.', ja: '`VID track` 定数。' },
  trackId: { en: '`id` of a track from `VID Get tracks`; -1 turns subtitles off.', ja: '`VID Get tracks` が返すトラックの `id`。-1 は字幕をオフにする。' },
  visible: { en: 'True to show.', ja: 'True で表示。' },
  index: { en: 'Chapter number, from 1.', ja: 'チャプター番号 (1 から)。' },
  time: { en: 'Time in seconds, or `VID current time`. Omitted: 0, the first frame.', ja: '時間 (秒) または `VID current time`。省略すると 0 (最初のフレーム)。' },
  'VID Get file picture/time': { en: 'Time in seconds.', ja: '時間 (秒)。' },
  'VID CAPTURE TO FILE/time': { en: 'Time in seconds, or `VID current time`.', ja: '時間 (秒) または `VID current time`。' },
  width: { en: 'Largest width in pixels; 0 or omitted: no limit.', ja: '最大の幅 (ピクセル)。0 または省略で制限なし。' },
  height: { en: 'Largest height in pixels; 0 or omitted: no limit.', ja: '最大の高さ (ピクセル)。0 または省略で制限なし。' },
  path: { en: 'Absolute path of the new file.', ja: '新しいファイルの絶対パス。' },
  format: { en: '`"png"` or `"jpeg"`.', ja: '`"png"` または `"jpeg"`。' },
  methodName: { en: 'Project method to call; empty to stop.', ja: '呼び出すプロジェクトメソッド。空文字列で停止。' },
  timeInterval: { en: 'Seconds between `time` events; 0 or omitted: none.', ja: '`time` イベントの間隔 (秒)。0 または省略で発生しない。' },
  code: { en: 'An error code.', ja: 'エラーコード。' },
  'VID Get last error/area': { en: 'Token, or 0 for the last call of this process.', ja: 'トークン。0 はこのプロセスの最後の呼び出し。' },
  'VID DELETE OFFSCREEN AREA/area': { en: 'Token from `VID New offscreen area`.', ja: '`VID New offscreen area` が返したトークン。' },
};

/** Options of VID SET SOURCE. VID Probe file accepts timeout only. */
export const options = {
  autoplay: { en: 'Start as soon as the media is ready. Default: the design property.', ja: '準備ができ次第再生する。既定値はデザインプロパティ。' },
  loop: { en: 'Repeat. Stays set for the area.', ja: '繰り返す。エリアの設定として残る。' },
  muted: { en: 'Mute. Stays set for the area.', ja: '消音。エリアの設定として残る。' },
  volume: { en: '0 to 1. Stays set for the area.', ja: '0 から 1。エリアの設定として残る。' },
  rate: { en: '0.25 to 4, positive only. Stays set for the area.', ja: '0.25 から 4 の正の値。エリアの設定として残る。' },
  startTime: { en: 'First position in seconds. Default 0.', ja: '最初の位置 (秒)。既定値は 0。' },
  wait: { en: 'Wait until the media is open. Default True offscreen; on a form, True returns 11.', ja: '開くまで待つ。オフスクリーンの既定値は True。フォームで True を指定すると 11 が返る。' },
  timeout: { en: 'Seconds allowed for opening, and later for each frame: above 0, up to 120. Default 15.', ja: '開く処理と、その後の各フレームの取得に許す秒数。0 より大きく 120 以下。既定値は 15。' },
};

export const notes = {
  'VID New offscreen area': {
    en: ['The session has no picture on screen and never makes a sound. Use it to read a file in a form, a worker or a method without a window.', 'Every token must be deleted with `VID DELETE OFFSCREEN AREA`.'],
    ja: ['画面に何も表示せず、音も出しません。フォーム、ワーカー、ウインドウのないメソッドでファイルを読み取るために使います。', 'トークンは必ず `VID DELETE OFFSCREEN AREA` で削除してください。'],
    code: '$a:=VID New offscreen area\nIf ($a=0)\n\tALERT(VID Get last error(0).message)\nEnd if' },
  'VID DELETE OFFSCREEN AREA': {
    en: ['Work that is still running is cancelled. A number is never used again, so an old token cannot reach another session.'],
    ja: ['実行中の処理は取り消されます。番号は再利用されないため、古いトークンが別のセッションを指すことはありません。'],
    code: '$e:=VID DELETE OFFSCREEN AREA($a)' },
  'VID SET SOURCE': {
    en: ['On a form, 0 means that the request was accepted. Wait for the `ready` or `error` event before you use the media.', 'Offscreen, the command waits, and the result says whether the file is open.', 'A source with a wrong form, or a wrong option, returns 2 and leaves the current media alone. Once accepted, the old media is gone even if the new one fails to open.', 'Accepted: an absolute path in POSIX or 4D platform form, and `http` or `https` addresses without a user name or password.'],
    ja: ['フォームでは、0 は要求が受け付けられたという意味です。メディアを使う前に `ready` または `error` イベントを待ってください。', 'オフスクリーンでは完了を待ち、ファイルが開いたかどうかを返します。', '形式が正しくないソースや誤ったオプションには 2 を返し、現在のメディアはそのまま残ります。受け付けた後は、新しいメディアを開けなくても前のメディアは失われます。', '指定できるのは、POSIX または 4D のプラットフォーム形式の絶対パスと、ユーザー名やパスワードを含まない `http`、`https` アドレスです。'],
    code: '$e:=VID SET SOURCE($a; $path; New object("autoplay"; True; "volume"; 0.6))' },
  'VID CLEAR': {
    en: ['The area becomes empty and its state 0. Volume, display mode and the event method stay. Use it also to give up on a slow network source.'],
    ja: ['エリアは空になり、状態は 0 になります。音量、表示モード、イベントメソッドは残ります。遅いネットワークソースをあきらめる時にも使えます。'],
    code: '$e:=VID CLEAR($a)' },
  'VID Get source': {
    en: ['Available while loading and after a failure too. An address can contain a signature or a private path, so do not log it without thinking.'],
    ja: ['読み込み中や失敗の後でも取得できます。アドレスには署名や非公開のパスが含まれることがあるため、ログへの記録には注意してください。'],
    code: '$text:=VID Get source($a)' },
  'VID Probe file': {
    en: ['Opens the file, reads its [MediaInfo](../../reference/objects/#mediainfo) and closes it. The only option is `timeout`.'],
    ja: ['ファイルを開き、[MediaInfo](../../reference/objects/#mediainfo) を読み取って閉じます。使えるオプションは `timeout` だけです。'],
    code: '$info:=VID Probe file($path; New object("timeout"; 5))\nIf (VID Get last error(0).code=0)\n\t$text:=String($info.width)+" x "+String($info.height)+", "+$info.videoCodec\nEnd if' },
  'VID Get media info': {
    en: ['Returns [MediaInfo](../../reference/objects/#mediainfo). Width and height are the picture as it is shown, after rotation. Error 7 before the media is ready.'],
    ja: ['[MediaInfo](../../reference/objects/#mediainfo) を返します。幅と高さは回転後の、表示される画面の大きさです。準備ができるまではエラー 7 です。'],
    code: '$info:=VID Get media info($a)\nIf (Bool($info.hasVideo))\n\t$text:=$info.container+" "+$info.videoCodec\nEnd if' },
  'VID Get capabilities': {
    en: ['Returns [Capabilities](../../reference/objects/#capabilities). `hardwareDecode` says what this computer can decode in hardware, not what a given file will use.'],
    ja: ['[Capabilities](../../reference/objects/#capabilities) を返します。`hardwareDecode` はこのコンピューターがハードウェアでデコードできる形式を示すもので、特定のファイルで実際に使われることを示すものではありません。'],
    code: '$info:=VID Get capabilities\n$text:=$info.backend  // "avfoundation" or "mediafoundation"' },
  'VID Get version': {
    en: ['The same number as the release.'], ja: ['リリースと同じ番号です。'], code: '$text:=VID Get version' },
  'VID PLAY': {
    en: ['After the end, playback starts again from the start of the range.', 'While loading, the command is remembered and playback starts when the media is ready.', 'The `play` event comes when the clock really moves, a moment after the command.', 'A rate that the media cannot play returns 11; a rate outside 0.25 to 4 returns 2.'],
    ja: ['終わりに達した後は、範囲の始めから再生します。', '読み込み中に呼び出すと記憶され、準備ができた時に再生が始まります。', '`play` イベントは時計が実際に動き出した時、コマンドの少し後に届きます。', 'メディアが再生できない速度には 11、0.25 から 4 の範囲外の速度には 2 を返します。'],
    code: '$e:=VID PLAY($a)  // the remembered speed\n$e:=VID PLAY($a; 1.5)' },
  'VID PAUSE': {
    en: ['Calling it again does no harm. While loading, it cancels autoplay.'], ja: ['繰り返し呼び出しても問題ありません。読み込み中は自動再生を取り消します。'], code: '$e:=VID PAUSE($a)' },
  'VID STOP': {
    en: ['Sends `pause` if the media was playing, then `seeked` when the start is reached. A live stream only pauses.'],
    ja: ['再生中だった場合は `pause`、始めに戻ると `seeked` が届きます。ライブ配信では一時停止だけを行います。'],
    code: '$e:=VID STOP($a)' },
  'VID SEEK': {
    en: ['The `seeked` event gives the time that was reached. Of many quick seeks, only the last one is reported.', 'Playback continues after the seek if it was running. Outside the range or the duration: error 8.', 'Use a tolerance such as 0.5 while the user drags a slider, and an exact seek on release.'],
    ja: ['`seeked` イベントが到達した時間を伝えます。続けて何度も移動した場合は、最後の 1 回だけが報告されます。', '再生中だった場合は移動後も再生を続けます。範囲や長さの外はエラー 8 です。', 'スライダーのドラッグ中は 0.5 などの許容誤差を使い、離した時に正確に移動してください。'],
    code: '$e:=VID SEEK($a; 12.5; 0.5)  // while dragging\n$e:=VID SEEK($a; 12.5)  // on release' },
  'VID Get time': {
    en: ['During a seek this is still the old time. Error 7 before the media is ready.'], ja: ['移動中は移動前の時間を返します。準備ができるまではエラー 7 です。'], code: '$seconds:=VID Get time($a)' },
  'VID Get duration': {
    en: ['Test for a positive value before you divide by it.'], ja: ['割り算に使う前に、正の値であることを確認してください。'],
    code: '$seconds:=VID Get duration($a)\nIf ($seconds>0)\n\t$percent:=VID Get time($a)/$seconds*100\nEnd if' },
  'VID STEP FRAME': {
    en: ['Steps by the real times of the frames, so it is right for variable frame rates. At either end: error 8. Audio and live streams: error 11.'],
    ja: ['実際のフレームの時間に従うため、可変フレームレートでも正しく動きます。始めや終わりを越えるとエラー 8、音声とライブ配信ではエラー 11 です。'],
    code: '$e:=VID STEP FRAME($a; 1)\n$e:=VID STEP FRAME($a; -1)' },
  'VID SET RATE': {
    en: ['A paused player stays paused and uses the new speed when it plays. Same limits as `VID PLAY`.'], ja: ['一時停止中は停止したままで、次の再生から新しい速度になります。制限は `VID PLAY` と同じです。'], code: '$e:=VID SET RATE($a; 2)' },
  'VID Get rate': {
    en: ['0 while paused, buffering or ended, whatever speed was set.'], ja: ['一時停止、バッファリング、終了の間は、設定した速度に関係なく 0 です。'], code: '$rate:=VID Get rate($a)' },
  'VID SET LOOP': {
    en: ['Each pass starts after a pause of about 0.1 to 0.2 s. With a loop there is no `ended` event. Live streams: error 11.'],
    ja: ['次の繰り返しの前に約 0.1 から 0.2 秒止まります。ループ中は `ended` イベントが発生しません。ライブ配信ではエラー 11 です。'],
    code: '$e:=VID SET LOOP($a; True)' },
  'VID Get loop': { en: ['Compare with 1; the result is not a Boolean.'], ja: ['結果はブール値ではないので、1 と比較してください。'], code: '$looping:=(VID Get loop($a)=1)' },
  'VID SET RANGE': {
    en: ['Playback ends, or loops, at the end of the range. Loading another source removes it.', 'Start at or after end: error 2. Outside the duration: error 8.'],
    ja: ['範囲の終わりで再生が終了するか、ループします。別のソースを読み込むと解除されます。', '開始が終わり以降の場合はエラー 2、長さを超える場合はエラー 8 です。'],
    code: '$e:=VID SET RANGE($a; 10; 15)\n$e:=VID SET LOOP($a; True)' },
  'VID CLEAR RANGE': { en: ['Playback goes on where it is.'], ja: ['現在の位置から再生を続けます。'], code: '$e:=VID CLEAR RANGE($a)' },
  'VID Get state': {
    en: ['Works at any time, also without an event method. See the [state constants](../../reference/constants/#vid-state).'],
    ja: ['イベントメソッドがなくても、いつでも使えます。[状態の定数](../../reference/constants/#vid-state)を参照してください。'],
    code: 'If (VID Get state($a)=VID state playing)\n\t$e:=VID PAUSE($a)\nEnd if' },
  'VID Get buffered end': { en: ['For a local file this is its duration.'], ja: ['ローカルファイルでは長さと同じ値です。'], code: '$seconds:=VID Get buffered end($a)' },
  'VID SET VOLUME': { en: ['A value outside 0 to 1 returns 2. Each area has its own volume.'], ja: ['0 から 1 の範囲外には 2 を返します。音量はエリアごとに独立しています。'], code: '$e:=VID SET VOLUME($a; 0.6)' },
  'VID Get volume': { en: ['Not the volume of the computer.'], ja: ['コンピューターの音量ではありません。'], code: '$volume:=VID Get volume($a)' },
  'VID SET MUTED': { en: ['The volume is kept and comes back when you unmute.'], ja: ['音量は保持され、消音を解除すると元に戻ります。'], code: '$e:=VID SET MUTED($a; True)' },
  'VID Get muted': { en: ['Compare with 1; the result is not a Boolean.'], ja: ['結果はブール値ではないので、1 と比較してください。'], code: '$silent:=(VID Get muted($a)=1)' },
  'VID SET DISPLAY MODE': {
    en: ['Fit shows the whole picture with bars, fill covers the area and crops, stretch ignores the proportions, and actual size shows one pixel of the video per screen pixel.'],
    ja: ['全体表示は余白を付けて画面全体を表示し、塗りつぶしはエリアを覆ってはみ出しを切り取ります。引き伸ばしは縦横比を無視し、実寸は動画の 1 ピクセルを画面の 1 ピクセルで表示します。'],
    code: '$e:=VID SET DISPLAY MODE($a; VID display fill)' },
  'VID Get display mode': { en: ['One of the four `VID display` constants.'], ja: ['4 つの `VID display` 定数のいずれかです。'], code: '$mode:=VID Get display mode($a)' },
  'VID SET BACKGROUND COLOR': { en: ['Fills the bars beside the picture, and the empty area.'], ja: ['画面の横の余白と、空のエリアを塗ります。'], code: '$e:=VID SET BACKGROUND COLOR($a; 0x001B2230)' },
  'VID SET FULLSCREEN': {
    en: ['The video fills the screen that holds the area. Playback is not interrupted. Escape always leaves.'],
    ja: ['エリアがある画面いっぱいに動画を表示します。再生は中断しません。Esc でいつでも終了できます。'],
    code: '$e:=VID SET FULLSCREEN($a; True)' },
  'VID Get fullscreen': { en: ['Still 0 right after the command; wait for `fullscreenChange`.'], ja: ['コマンドの直後はまだ 0 です。`fullscreenChange` を待ってください。'], code: '$full:=(VID Get fullscreen($a)=1)' },
  'VID Get tracks': {
    en: ['Each element is a [Track](../../reference/objects/#track). Its `type` is a text, while the commands take a `VID track` constant.'],
    ja: ['各要素は [Track](../../reference/objects/#track) です。`type` はテキストですが、コマンドには `VID track` 定数を渡します。'],
    code: '$tracks:=VID Get tracks($a).query("type = :1"; "audio")' },
  'VID SELECT TRACK': {
    en: ['The `trackChange` event confirms the change. An ID that does not exist returns 2; a track that cannot be switched, or an offscreen token, returns 11.'],
    ja: ['`trackChange` イベントが変更を確認します。存在しない ID には 2、切り替えられないトラックとオフスクリーントークンには 11 を返します。'],
    code: '$tracks:=VID Get tracks($a).query("type = :1 and language = :2"; "audio"; "ja")\nIf ($tracks.length>0)\n\t$e:=VID SELECT TRACK($a; VID track audio; $tracks[0].id)\nEnd if' },
  'VID Get selected track': { en: ['Returns the `id` of the [Track](../../reference/objects/#track).'], ja: ['[Track](../../reference/objects/#track) の `id` を返します。'], code: '$id:=VID Get selected track($a; VID track audio)' },
  'VID SET SUBTITLES VISIBLE': {
    en: ['Uses the last selected subtitle track, else the default one, else the first. A file without subtitles returns 11, and so does every file on Windows.'],
    ja: ['最後に選択した字幕トラック、なければ既定のもの、なければ最初のものを使います。字幕のないファイルには 11 を返します。Windows ではすべてのファイルで 11 になります。'],
    code: '$e:=VID SET SUBTITLES VISIBLE($a; True)' },
  'VID Get subtitles visible': { en: ['Says that subtitles are on, not that a line is on screen now.'], ja: ['字幕がオンであることを示します。今、字幕が表示されているという意味ではありません。'], code: '$on:=(VID Get subtitles visible($a)=1)' },
  'VID Get chapters': {
    en: ['Each element is a [Chapter](../../reference/objects/#chapter). An empty collection without an error means that the file has none.', 'Not available on Windows: the collection is empty and `VID Get last error` gives 11.'],
    ja: ['各要素は [Chapter](../../reference/objects/#chapter) です。エラーのない空のコレクションは、チャプターがないことを示します。', 'Windows では使えません。コレクションは空で、`VID Get last error` は 11 です。'],
    code: 'For each ($chapter; VID Get chapters($a))\n\t$text:=$text+$chapter.title+Char(Carriage return)\nEnd for each' },
  'VID SEEK TO CHAPTER': { en: ['An exact seek: `seeked` confirms it. A number without a chapter returns 2. On Windows the command always returns 11 once the media is ready.'], ja: ['正確に移動し、`seeked` が完了を伝えます。存在しない番号には 2 を返します。Windows では、メディアの準備ができた後は常に 11 を返します。'], code: '$e:=VID SEEK TO CHAPTER($a; 1)' },
  'VID Get tags': {
    en: ['Returns [Tags](../../reference/objects/#tags). The common fields are always there, empty when the file has no such tag; `raw` holds the tags as the file names them.'],
    ja: ['[Tags](../../reference/objects/#tags) を返します。共通の属性は常に存在し、タグがなければ空です。`raw` にはファイル内の名前のままのタグが入ります。'],
    code: '$tags:=VID Get tags($a)\n$text:=$tags.title+" – "+$tags.artist' },
  'VID Get file tags': { en: ['For one value from one file. To read several things, open the file once in an offscreen session.'], ja: ['1 つのファイルから 1 度だけ読む時に使います。複数の情報を読む時は、オフスクリーンセッションでファイルを 1 度だけ開いてください。'], code: '$tags:=VID Get file tags($path)' },
  'VID Get artwork': { en: ['The embedded image itself, such as an album cover. Images over 16 MiB return 14.'], ja: ['アルバムカバーなど、埋め込まれた画像そのものです。16 MiB を超える画像には 14 を返します。'], code: '$picture:=VID Get artwork($a)' },
  'VID Get picture': {
    en: ['The player does not move or pause. The picture is upright, in display proportions, without subtitles or bars.', 'With a width and a height, the picture fits inside them. With one of them, the other follows.', 'For an audio file the result is its artwork, else error 9. At or after the end: error 8.', 'On Windows a frame of HDR video gives error 11.'],
    ja: ['プレーヤーは移動も停止もしません。ピクチャーは正しい向きと表示の縦横比で、字幕や余白を含みません。', '幅と高さを指定すると、その中に収まる大きさになります。一方だけを指定すると、もう一方は比率に従います。', '音声ファイルではアートワークを返し、なければエラー 9 です。終わり以降の時間はエラー 8 です。', 'Windows では、HDR 動画のフレームはエラー 11 になります。'],
    code: '$picture:=VID Get picture($a; VID current time)\n$picture:=VID Get picture($a; 12.5; 320; 180)' },
  'VID Get file picture': { en: ['Opens and closes the file for one frame. For many frames, use an offscreen session.'], ja: ['1 フレームのためにファイルを開いて閉じます。多くのフレームを取得する時はオフスクリーンセッションを使ってください。'], code: '$picture:=VID Get file picture($path; 3; 320; 180)' },
  'VID CAPTURE TO FILE': {
    en: ['An existing file, or the source itself, is never overwritten: the command fails instead. Nothing is left behind after a failure.'],
    ja: ['既存のファイルやソース自体は上書きせず、エラーを返します。失敗しても途中のファイルは残りません。'],
    code: '$e:=VID CAPTURE TO FILE($a; $path; VID current time; "png")' },
  'VID SET EVENT METHOD': {
    en: ['The method runs in the process of the form, after your current code has finished. See [Events](../../guide/events/).', 'A new call replaces the method and drops events that were waiting.'],
    ja: ['メソッドはフォームのプロセスで、現在のコードが終わった後に実行されます。[イベント](../../guide/events/)を参照してください。', 'もう一度呼び出すとメソッドが置き換わり、待っていたイベントは破棄されます。'],
    code: '$e:=VID SET EVENT METHOD($a; "VideoEvent"; 0.25)\n$e:=VID SET EVENT METHOD($a; "")  // stop' },
  'VID Get event method': { en: ['The name as you gave it.'], ja: ['指定した名前をそのまま返します。'], code: '$text:=VID Get event method($a)' },
  'VID Get last error': {
    en: ['Returns an [Error](../../reference/objects/#error). With a token it also tells about failures that came later, such as a file that did not open.', 'Read it before your next command: a command that succeeds clears it.'],
    ja: ['[Error](../../reference/objects/#error) を返します。トークンを渡すと、ファイルを開けなかったなど、後から起きた失敗もわかります。', '成功したコマンドが消去するため、次のコマンドの前に読み取ってください。'],
    code: '$error:=VID Get last error($a)\nIf ($error.code#0)\n\tALERT($error.message)\nEnd if' },
  'VID Get error text': { en: ['In English. In code, compare the number with a `VID err` constant, not the text.'], ja: ['英語のテキストです。コードではテキストではなく、番号を `VID err` 定数と比較してください。'], code: '$text:=VID Get error text(VID err codec missing)' },
};

/** What to do about each error, by code. The short text comes from the plug-in itself. */
export const errors = [
  { en: 'Success, or accepted on a form.', ja: '成功。フォームでは受け付けられたことを示す。' },
  { en: 'The form is closed, the token was deleted, or it belongs to another process.', ja: 'フォームが閉じた、トークンを削除した、または別のプロセスのトークン。' },
  { en: 'Check the values, the option names and that the path is absolute.', ja: '値、オプション名、パスが絶対パスであることを確認する。' },
  { en: 'Check the path.', ja: 'パスを確認する。' },
  { en: 'Convert to MP4. On macOS check the file extension too: it must match the format.', ja: 'MP4 に変換する。macOS では拡張子が形式と一致していることも確認する。' },
  { en: 'Convert to H.264 and AAC.', ja: 'H.264 と AAC に変換する。' },
  { en: 'Windows: install the extension from the Microsoft Store, or the Media Feature Pack on Windows N.', ja: 'Windows: Microsoft Store の拡張機能、Windows N では Media Feature Pack をインストールする。' },
  { en: 'Wait for the `ready` event.', ja: '`ready` イベントを待つ。' },
  { en: 'Stay inside the range, and below the duration.', ja: '範囲の中で、長さより小さい値にする。' },
  { en: 'There is no frame, or an audio file has no artwork.', ja: 'フレームがない、または音声ファイルにアートワークがない。' },
  { en: 'The file is often damaged (on Windows, a damaged file can also give 4). `nativeMessage` has the words of the system.', ja: '多くの場合はファイルの破損 (Windows では 4 になることもある)。`nativeMessage` にシステムのメッセージが入る。' },
  { en: 'Not possible for this kind of area or media. See the [limits](../../guide/limits/).', ja: 'この種類のエリアまたはメディアではできない。[制限](../../guide/limits/)を参照。' },
  { en: 'Check the connection, or give a longer `timeout`.', ja: '接続を確認するか、`timeout` を長くする。' },
  { en: 'Check permissions, the network or the destination. On macOS, a server must support byte ranges.', ja: '権限、ネットワーク、保存先を確認する。macOS では、サーバーがバイト範囲に対応している必要がある。' },
  { en: 'Ask for a smaller picture, or wait for running work.', ja: '小さいピクチャーを要求するか、実行中の処理を待つ。' },
  { en: 'Another source, a clear or a close came first.', ja: '別のソース、消去、または閉じる処理が先に行われた。' },
];

/** Fields of the result objects (contracts/results.json) that need a word. */
export const fields = {
  MediaInfo: {
    container: ['`mp4`, `mov`, `mp3`…', '`mp4`、`mov`、`mp3` など'], duration: ['Seconds; -1 when unknown or live', '秒。不明またはライブでは -1'], seekable: ['False for live streams', 'ライブ配信では False'], live: ['A live stream', 'ライブ配信'],
    width: ['As shown, after rotation', '回転後の表示幅'], height: ['As shown, after rotation', '回転後の表示の高さ'], encodedWidth: ['As stored in the file', 'ファイル内の幅'], encodedHeight: ['As stored in the file', 'ファイル内の高さ'],
    rotation: ['Degrees clockwise', '時計回りの角度'], frameRate: ['Nominal frames per second; not for computing times', '公称のフレーム毎秒。時間の計算には使わない'], bitRate: ['Bits per second', 'ビット毎秒'], hasAudio: ['Has sound', '音声がある'], hasVideo: ['Has a picture; cover art does not count', '映像がある。カバー画像は含まない'],
    videoCodec: ['`h264`, `hevc`, `prores`, `av1`…', '`h264`、`hevc`、`prores`、`av1` など'], audioCodec: ['`aac`, `mp3`, `flac`, `pcm`…', '`aac`、`mp3`、`flac`、`pcm` など'], hdr: ['Empty for standard video', '標準の映像では空'], colorPrimaries: ['Such as `bt709`', '`bt709` など'], transferFunction: ['Such as `bt709`', '`bt709` など'],
    hardwareDecoding: ['Null: the system does not say', 'Null はシステムが示さないことを表す'], preferredRate: ['From the file; not applied', 'ファイル内の値。適用はされない'], preferredVolume: ['From the file; not applied', 'ファイル内の値。適用はされない'] },
  Track: {
    id: ['For the track commands', 'トラックのコマンドに渡す番号'], type: ['`video`, `audio` or `subtitle`', '`video`、`audio`、`subtitle`'], language: ['Such as `ja`', '`ja` など'], title: ['Name, if any', '名前 (あれば)'], codec: ['As in MediaInfo', 'MediaInfo と同じ'], width: ['Video only', '映像のみ'], height: ['Video only', '映像のみ'],
    channels: ['Audio only', '音声のみ'], sampleRate: ['Hz, audio only', 'Hz、音声のみ'], isDefault: ['Chosen by the file', 'ファイルの既定'], isEnabled: ['Selected now', '現在選択中'] },
  Chapter: { index: ['From 1', '1 から'], title: ['Name', '名前'], start: ['Seconds', '秒'], end: ['Seconds; -1 when unknown', '秒。不明なら -1'] },
  Tags: {
    title: ['', ''], artist: ['', ''], album: ['', ''], albumArtist: ['', ''], composer: ['', ''], genre: ['', ''], track: ['4 for `4/12`', '`4/12` なら 4'], disc: ['As for track', 'track と同じ'], date: ['As written in the file', 'ファイルの表記のまま'], comment: ['', ''], description: ['', ''], copyright: ['', ''], encoder: ['', ''],
    creationDate: ['When it was recorded', '撮影日時'], location: ['Position of the recording; private information', '撮影場所。個人情報'], make: ['Camera maker', 'カメラのメーカー'], model: ['Camera model', 'カメラの機種'], software: ['', ''], raw: ['Every text tag, see RawTag', 'すべてのテキストタグ。RawTag を参照'] },
  RawTag: { key: ['Name in the file', 'ファイル内の名前'], value: ['', ''], format: ['Such as `quicktime`', '`quicktime` など'], language: ['', ''] },
  Error: {
    code: ['A `VID err` constant; 0 for no error', '`VID err` 定数。0 はエラーなし'], message: ['For people', '人が読むための説明'], operation: ['What was being done', '実行していた処理'], nativeDomain: ['Where the system reports it', 'システム側の分類'], nativeCode: ['The code of the system, as text', 'システムのコード (テキスト)'],
    nativeMessage: ['The message of the system', 'システムのメッセージ'], generation: ['Counts the loads of the area', 'エリアの読み込み回数'] },
  Capabilities: {
    platform: ['`macos` or `windows`', '`macos` または `windows`'], backend: ['`avfoundation` or `mediafoundation`', '`avfoundation` または `mediafoundation`'], available: ['False when the media system is missing', 'メディア機能がない場合は False'], hardwareDecode: ['See HardwareDecode', 'HardwareDecode を参照'],
    missingExtensions: ['Codec extensions known to be missing', '不足していると確認できたコーデック拡張機能'], features: ['See Features', 'Features を参照'] },
  HardwareDecode: { h264: ['', ''], hevc: ['', ''], av1: ['', ''], vp9: ['', ''], prores: ['', ''] },
  Features: { fullscreen: ['', ''], headless: ['Works without a window', 'ウインドウなしで動作'], chapters: ['', ''], trackSelection: ['', ''], externalSubtitles: ['Always False', '常に False'], drm: ['Always False', '常に False'] },
};
