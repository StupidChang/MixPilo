# MixPilot 離線模型升級與驗收

## 現況
RC2 使用規則式 DSP。ai/ 是開發用獨立程序，沒有接入宿主，也不會改寫插件參數。模型標籤僅供研究。示範輸入只能是 16 kHz 單聲道 15600 個正規化 float32 小端樣本。協定 1 經匿名管線傳輸，P 為心跳，A 加固定大小二進位資料為一次分類，結果每行一筆 JSON。程序結束即釋放模型。沒有磁碟音檔或雲端推論。

## 重現開發測試
在專案根目錄以 Windows x64 Python 3.11 執行。前兩步需網路，第三步離線。測試使用合成訊號。

    python -m pip install --only-binary=:all: --target build/ai-runtime -r ai/requirements.txt
    python ai/fetch_pack.py
    python ai/test_worker.py

官方模型卡 https://huggingface.co/litert-community/MediaPipe-AudioClassifier-YAMNet 。固定來源修訂、SHA-256、輸入規格、標籤與模型 ID 見 yamnet-v1.json。下載器驗證後才搬入獨立版本目錄，現有檔不覆蓋。模型權重與套件都不進 Git。發布前須核對權重、執行環境、JUCE 與第三方授權、告知文件和簽章。雜湊只驗證與受信任清單一致，不能代替簽章。

## 升級約定
- 保留 VST3 類別、參數 ID、範圍、角色順序和 PilotBus 根節點。保存實際 DSP 數值。未來模型資訊用可選 Analysis 子節點，更新或缺少模型不得自動重算舊歌。
- 新模型另建不可變 ID、契約和測試。先驗證再啟用，保留舊包供回退。更換前處理、標籤或 IPC 格式需另設版本。正式安裝程式與自動回退尚未實作。
- 接入前以宿主樣本位置和歌曲識別隔離群組，處理停止、跳轉、循環與缺失時間戳。音訊執行緒只送有界緩衝，滿載放棄分析。後台降混、重取樣及推論。每個宿主行程共用一個服務，回覆攜帶工作版本，過期即丟棄。超時、缺包或錯誤保留 DSP。
- 商用驗收依 MIXING_VALIDATION.md，另比較等響度原音、規則、AI 輔助三組。測主奏切換、正常和聲、稀有樂器誤報和負載。通過前不由分類標籤決定削減。
