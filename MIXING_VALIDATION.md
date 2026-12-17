# MixPilot 混音依據與發布條件

## 建議規則

以下是本專案的設計決策。來源支持技法的使用，未驗證本插件的演算法。新實例預設維持原音，禁止把固定處理百分比當成曲風標準。

| 可聽見的問題 | 優先比較 | 何時撤回 | 依據 |
|---|---|---|---|
| 少數字被蓋過 | 原混音、逐句音量自動化、必要時分段 EQ | 表情變平或其他字太突出 | [實際混音案例](https://www.soundonsound.com/techniques/mix-rescue-sambasevam-shanmugam) |
| 唱句期間失真吉他蓋住咬字 | 比較吉他音量自動化與人聲觸發的吉他動態 EQ | 吉他變薄、抽動或未改善辨識 | [技法示例，並非該歌曲的實測結果](https://www.soundonsound.com/reviews/izotope-neutron) |
| 長殘響的齒音、瞬態拖尾 | 暫時靜音回送定位來源，再比較降低個別 Send 或處理送入的訊號 | 空間或節奏表情受損 | [實際混音案例](https://www.soundonsound.com/techniques/mix-rescue-jay-menon) |
| 只有頻譜重疊 | 只標候選區段，保留原聲 | 無可聽劣化就不建議削減 | [Pro-Q 3 手冊 Show Collisions](https://www.fabfilter.com/downloads/pdf/help/ffproq3-manual.pdf) |

共用 RC 48 回送無法直接歸因至單獨樂器。Drum BUS 不等於獨立 Kick。混合訊號不足時，明示需額外訊號或人工判斷。轉場 FX、Lead 與自動化保留原始意圖。禁止僅憑整曲 RMS 追平各軌。

## 驗收紀錄要求

- 記錄版本、作業系統、宿主、取樣率、緩衝大小、工程、量測位置、可重現步驟、預期與實測。未執行一律標示待驗證。
- 核心測試只驗證已覆蓋的數值。頻譜另測正弦波、相反極性、靜音、頻帶邊界、關窗重開及跨 BUS 時間一致性。
- 正式建置後跑 [Steinberg validator](https://steinbergmedia.github.io/vst3_dev_portal/pages/What%2Bis%2Bthe%2BVST%2B3%2BSDK/Validator.html)，再進 Studio One 7 驗證旁通抵消、自動化、重開、離線輸出、多首歌隔離與實際工程負載。
- 使用有權使用的分軌，比較原混音、人工微調、插件建議。對整體輸出匹配聆聽響度並隨機切換，記錄咬字、音色、瞬態、抽動及空間變化。包含無需處理的負例。保留未參與調參的歌曲，請有實務經驗的混音師獨立評聽並記錄退步案例。未完成前不宣稱商用品質。
