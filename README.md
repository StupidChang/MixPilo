# MixPilot 1.0.0 RC4｜Windows x64 VST3 試用指南

候選版，尚未完成 Studio One 7、實際音樂盲聽與商用發布驗收。使用歌曲副本，先備份舊版與工程。關閉宿主，複製整個 MixPilot.vst3 資料夾至 %LOCALAPPDATA%\Programs\Common\VST3，避免相同 ID 的舊版並存，再開宿主掃描。需要回退時關閉宿主並還原舊版套件與工程副本。

## RC4 圖解教學與安裝精靈

在插件頂部按「圖解教學」查看六頁離線操作示意。主奏 BUS 選 Lead 可避免新增自動削減，已有的削減會保留。詳見 [繁中快速指南](QUICKSTART-zh-TW.md)。

要自行製作 EXE，先執行 `build.cmd`，將 `build\MixPilot_artefacts\Release\VST3\MixPilot.vst3` 整個資料夾和 `QUICKSTART-zh-TW.md` 複製到 `build\rc4-package\`，再用 Inno Setup 6.7.4 編譯 `MixPilot.iss`。輸出在 `dist\`。安裝前請關閉宿主並備份舊版。

## 整組試聽

1. 先手動平衡音量。每個要比較的立體聲樂器 BUS 最後一格各插入一個 MixPilot。不要同時加入子軌和它的總線。原有 Send 保留。不把 Master、Long FX 或 FX Events 當樂器加入。
2. 樂器標籤選填。Unassigned 可直接加入 Group EQ，清單顯示 Bus 加上實例編號。需要手動效果時選擇可調角色。沒有自動樂器辨識。若 Master 或殘響回送也插入插件，務必指定對應角色或不要 Join。
3. 同一首歌選相同 Group A–H，每個要調整的實例按 Join，已加入會顯示 Leave。各歌曲必須使用不同組別，包含另存副本。只有同一插件模組與行程、同取樣率才可整組處理。關閉 Original、RMS match 和宿主自動化寫入。確認 joined 數量正確。
4. 播放樂器齊全的一段，任選一個已加入的視窗按 Auto EQ，持續播放約六秒，期間可以關閉全部視窗。過程可 Cancel。只需開這個視窗。完成會自動寫入符合條件的實例，每個最多一段 Q 4、−1.5 dB 靜態削減，保留原三段 EQ 和音量。沒有候選時顯示 No new cuts。右側星號表示已有 Group EQ 設定，個別視窗底部可查看頻率。
5. 比較整段效果，尤其注意主旋律、咬字和音色是否變薄。Undo group 可從任一仍加入同組的實例還原本輪未被修改的削減。Clear auto 單獨移除本機 Group EQ。Leave 只退出後續分析。儲存會保留處理，不保留加入資格或整組復原記錄。重開後若只要播放不必再 Join。再次分析前先清掉要重算的舊自動 EQ。
6. 其他控制與過往限制見專案 README。Try -2 dB 為另一項手動功能，只針對本機突出峰值。RMS match 會影響實際輸出。

## 判讀限制

每次更新比較相同 FFT 頻點，尋找 180 Hz 到 12 kHz 的突出峰值。本機需比另一 BUS 大 1.5–6 dB，並且高出左右各四個頻點至少 10 dB。以四分之一倍頻程區間累積，至少 60 次有效更新且同區占 65% 才試削。這些門檻是工程假設，可能誤削正常和聲，也可能完全不調整。使用視窗更新時間，沒有逐樣本跨軌同步、全曲優先權判斷或自動音量平衡。正式混音前逐一聽確認。

## RC2 共用控制器
同一模組、同一行程、同一取樣率與組別共用分析進度、取消、結果與一次整組復原。從任一符合條件的已加入 BUS 按 Auto EQ 後，不必再去其他視窗按一次。Cancel 會取消整組分析。關閉所有插件視窗仍會繼續，宿主需持續播放並處理訊息。加入成員或設定變動可能使分析取消。

Bus monitor 依實例順序排列，底色標示本機，超過五列時按頁碼切換，頁碼與 Overlay 同組共享。清單包含同組的監看對象，實際分析數看底部 joined。Local、Freeze、頻譜游標、單機試聽、手動參數與 Original 各自獨立。介面約每秒刷新 24 次，不提供跨軌逐樣本對齊。不同歌曲仍須指定不同組別。重新載入工程後需再 Join，復原紀錄不隨工程儲存。

## 以下為歷史版本記錄

# MixPilot Bus 0.5.0｜Windows x64 試用原型

備份工程和舊版後，將整個 MixPilot.vst3 套件放進 %LOCALAPPDATA%\Programs\Common\VST3，避免同 ID 多版共存。Studio One 尚待驗收。

## Shared Band
將同首歌的樂器 BUS 設成相同 A–H 組別，開啟 Overlay 並播放。不同歌曲要使用不同組別。下方顯示目前最強的一組持續重疊候選、對方角色、頻帶、持續秒數，以及該 FFT 頻點的本機減對方電平差。負值表示本機較小。藍色區域只供聆聽定位，不會調整音量或 EQ。Local peak 和 Try -2 dB 只針對本機突出頻率，與藍區無關。

同取樣率、可編輯 BUS 才比對。60 Hz–16 kHz 分成 16 區，各次同一區內需有任一相同頻點雙方均達 −48 dBFS 且相差不超過 6 dB，至少 10 次雙方更新、持續 750 ms。區內頻點可變。刷新時間差超過 80 ms 或資料停更超過 125 ms 會重置。Freeze、關閉 Overlay 或切組後需重新累積。這些是待聽測門檻，使用介面更新時間，未做宿主樣本對齊，無法判定真正遮蔽、整軌響度或音質優劣。

MixPilot-0.5.0.png 為 JUCE 編輯器合成訊號示例。以下保留各版功能操作。
# MixPilot Bus 0.4.0｜Windows x64 試用原型

先備份工程與舊版，同一插件 ID 請只放一版在掃描路徑。將完整 MixPilot.vst3 資料夾複製到 %LOCALAPPDATA%\Programs\Common\VST3 後重新掃描。Studio One 尚待驗收。

## 三段 EQ
選擇可調 BUS 後，在 Clarity 切換 Band 1–3，Frequency、Q 和 Gain 隨選擇改變。三段會串接處理。Dynamic 1 和 Ext. key 永遠只控制第 1 段。第 2、3 段為靜態鐘形 EQ，預設 0 dB。

## 檢查突出頻率
播放問題段落並用 Freeze 固定讀值。底部顯示的是單一輸出 FFT 窗內的局部峰值，可能是樂器基音或泛音。只在確實聽到問題時試聽。候選範圍 180 Hz 至 12 kHz（上限另受取樣率限制），峰值至少 −60 dBFS，須高於兩側相隔 4 個頻點的讀值至少 10 dB。這些均為待聽測的工程假設。

Try -2 dB 立即寫入第 2 或 3 段中第一個增益為零的頻段，Q 設為 4。Keep 保留，Revert 還原該段三項設定。手動修改該段、關窗或重載工程後不再提供這次撤回。關窗不會取消處理，試聽時請避免開啟宿主自動化寫入。兩段都在使用時停用試聽。峰值音量助手的 Undo 只還原 Trim。

MixPilot-0.4.0.png 為五組合成訊號的 JUCE 編輯器渲染。下方保留前版操作說明，EQ 以本節為準。
# MixPilot Bus 0.3.0｜Windows x64 試用原型

請先備份工程。此版沿用既有插件 ID，另備份舊版套件，避免兩版同時放進掃描路徑。解壓後複製整個 MixPilot.vst3 資料夾到 %LOCALAPPDATA%\Programs\Common\VST3，重新掃描。尚未在 Studio One 驗收。

## 操作
- 選擇可編輯 BUS，先用 Trim 調整音量。Unassigned、Long FX、Master 保持原音。切換角色可能重新啟用先前設定。分組 Local 只看本機，A–H 手動共用，每首歌請用不同組。監看最多列五個實例，其他同組曲線仍可疊圖。
- Clarity 是單一頻段，Frequency、Q、Gain 設定中心頻率、選擇性與增益，Dynamic 是最大額外衰減。預設由本機頻帶觸發。宿主啟用立體聲 Key 輸入後可選 Ext. key，以外部訊號同頻帶觸發。此功能未經宿主路由驗證。
- Compress 控制雙聲道連動壓縮，Attack 正負值加強或收斂瞬態。Drive 混入 tanh 飽和，沒有過取樣，可能產生混疊。Width 控制側聲道比例，100% 為原寬。請留意電平及單聲道相容性。
- Original 暫時回原音。RMS match 以約 400 ms 能量平均補償整條處理鏈，增益限 0.5–2 倍，會改變實際輸出，無 LUFS 或真峰值保證。Reset FX 保留 Trim。雙擊旋鈕回預設。
- Peak assistant 只從最近一個分析窗檢查輸出樣本峰值，超過 −1 dBFS 時建議降低本機 Trim，按 Apply 套用，Undo 還原上一次套用。這是可試聽的起點，不能防止削波。Original 或 RMS match 開啟時停用建議。沒有自動全曲平衡、遮蔽判定、共振搜尋或第三方外掛控制。
- MixPilot-0.3.0.png 來自 MixPilotPreview 以五組合成訊號渲染的 JUCE 編輯器。頻譜繪圖在密集處取峰值，游標讀取最近單一 FFT 頻點。Release 建置後以 test.cmd 和 smoke.cmd 驗證。

## 歷史開發記錄（以下為舊版）
# MixPilot Bus 0.2.2 — 開發中

Windows x64 原型。執行 test.cmd 測試核心。執行 build.cmd 建置 VST3，本次使用本機 JUCE 9.0.7（JUCE/），smoke.cmd 使用此版 SDK 路徑。建置完成後執行 smoke.cmd 可驗證 VST3 載入及預設增益。建置完成後將 build/MixPilot_artefacts/Release/VST3/MixPilot.vst3 整個套件複製到 %LOCALAPPDATA%\Programs\Common\VST3，重新掃描插件。

## Studio One 7 試聽流程（待宿主驗證）

1. 先用歌曲副本，在 Drum、Bass、EG、Piano、Synth 等立體聲 BUS 的最後一格插入 MixPilot，分別選 BUS 名稱。保留原來的軌道 Sends。在 RC 48 後面插入另一份，指定 Long FX。可在總線插入 Master 觀察加總。轉場與衝擊音效選 FX Events，可手動微調。Long FX、Master 和 Unassigned 固定 0 dB。
2. 打開要調的 BUS，Monitor group 預設 Local。將同一首歌要比較的實例選為相同組別 A–H，Group overlay 疊加同組已命名實例的輸出。灰線是本機輸入，薄荷綠是本機輸出。讀值為 8192 點 Hann 窗、左右聲道功率平均的峰值頻譜。右欄為 Trim 設定，不是響度。量測點在插件位置，不包含後面的推桿或效果。
3. 循環播放主歌到副歌，調整本機 Trim，Original 暫時回到 0 dB，雙擊歸零。切換有約 15 ms 時間常數。切換前先留總線餘裕。純增益只會平移頻譜。各軌獨立送到 Plate 的量不受下游樂器 BUS Trim 控制。
4. 僅限同一行程、同一插件模組，側欄最多列出 14 個實例。同時開啟的歌曲必須手動選不同組，歌曲副本會沿用原分組，未做時間對齊。緩衝區溢出會捨棄過期資料並等待新一窗樣本。無自動混音、EQ、跨實例寫入或等響度匹配。SidechainPrototype.cpp 為舊版存檔，不參與建置。

## 發布前驗收（尚未完成）

- JUCE 編譯、VST3 validator、Studio One 掃描、存檔重開、複製與刪除實例、離線匯出、跨歌曲隔離。
- 0 dB 反相抵消，改增益時無爆音，左右反相正弦波頻譜不消失，與已知訊號比對頻率和 dB。
- 在實際 30–60 軌工程測 64/128/512 samples，記錄開關視窗時 CPU、掉音、延遲與不同 DPI 可讀性。
- 自動建議上線前，跨歌曲、跨段落做等響度盲聽，保留人工調整與一鍵撤回。

[混音依據與發布條件](MIXING_VALIDATION.md)

## 0.2.2 核心測試

執行 test.cmd，任一編譯或測試失敗即停止。spectrum_test.cpp 涵蓋四種取樣率與四種區塊長度下的 0 dB 逐位元比較、FFT 頻點對齊正弦波的同相／反相／單邊輸入、半幅輸出、靜音與分析緩衝溢出恢復。頻譜為雙聲道平均功率折算的正弦峰值，單邊訊號約低 3.01 dB。非頻點對齊訊號存在窗函數誤差。16 BUS 測速僅計入分析核心，排除宿主、畫圖、佇列與音訊處理。

## 0.2.2 監看與增益

- Freeze 凍結本機曲線並暫時隱藏疊圖，音訊照常處理。游標顯示最近 FFT 頻點與本機輸出 dBFS。開啟疊圖時，同取樣率同頻點雙方高於 −72 dBFS 且差距在 6 dB 內會顯示其他 BUS 數量。門檻僅用於觀察，時間未對齊，不能據此判定遮蔽或直接削減。
- prepare 後第一個非空區塊直接套用當前有效 Trim。之後仍以 15 ms 時間常數平滑。切換到 Unassigned、Long FX 或 Master 會回到 0 dB，切回可調角色會恢復保留的 Trim。更改前請留意電平。
- 舊檔缺少 group 時預設 Local。保留舊 BUS 選項順序。停止更新超過 450 ms 後，恢復時清除積存音訊並等候新頻譜窗。





