#include <Novice.h>
#include <mutex>
#include <queue>
#include <fstream>
#include <assert.h>
#include <sstream>
#include <map>

const char kWindowTitle[] = "LE2D_22_モリヤ_ユウゴ";

enum MapChipType {
	NONE, //0
	GROUND, //1
};

namespace {
	std::map<std::string, MapChipType> mapChipTable = {
		{"0",MapChipType::NONE},
		{"1",MapChipType::GROUND},
	};
}


// ブロックの個数
static inline const uint32_t kNumBlockVirtical = 23;
static inline const uint32_t kNumBlockHorizontal = 40;
// マップチップ
int map[kNumBlockVirtical][kNumBlockHorizontal] = {};

// ファイル読み込み関数
void LoadMapChipCsv(const std::string& filePath) {
	// ファイル読み込み
	std::ifstream file;
	file.open(filePath);
	assert(file.is_open());

	// マップチップCSV
	std::stringstream mapChipCsv;
	// ファイルの内容を文字列ストリームにコピー
	mapChipCsv << file.rdbuf();
	// ファイルを閉じる
	file.close();

	// CSVからマップチップデータを読み込む
	for (uint32_t i = 0; i < kNumBlockVirtical; ++i) {
		std::string line;
		getline(mapChipCsv, line);

		// １行分の文字列をストリームに変換して解析しやすくする
		std::istringstream line_stream(line);

		for (uint32_t j = 0; j < kNumBlockHorizontal; ++j) {
			std::string word;
			getline(line_stream, word, ',');

			if (mapChipTable.contains(word)) {
				map[i][j] = mapChipTable[word];
			}
		}
	}
}


// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, 1280, 720);

	// キー入力結果を受け取る箱
	char keys[256] = { 0 };
	char preKeys[256] = { 0 };

	// ブロックの大きさ
	int blockSize = 32;

	// スレッド関連
	std::mutex mutex;
	std::condition_variable condition;
	std::queue<int> q;
	bool exit = false;

	// バックグラウンドループ
	std::thread th([&]() {
		while (!exit) {
			int data;

			std::this_thread::sleep_for(std::chrono::milliseconds(2000));
			{
				std::unique_lock<std::mutex> uniqueLock(mutex);
				condition.wait(uniqueLock, [&]() { return !q.empty() || exit; });
				if (exit) {
					break;
				}
				data = q.front();
				q.pop();
			}
			// ★ バックグラウンドで重い処理
			if (data == 1) {
				LoadMapChipCsv("map.csv");
			}
		}
		});

	// メインループ
	while (Novice::ProcessMessage() == 0) {
		// フレームの開始
		Novice::BeginFrame();

		// キー入力を受け取る
		memcpy(preKeys, keys, 256);
		Novice::GetHitKeyStateAll(keys);

		if (keys[DIK_SPACE]) {
			std::unique_lock<std::mutex> uniqueLock(mutex);
			q.push(1);
			condition.notify_all();
		}



		// マップ描画
		for (int y = 0; y < kNumBlockVirtical; y++) {
			for (int x = 0; x < kNumBlockHorizontal; x++) {
				if (map[y][x] == GROUND) {
					Novice::DrawBox(x * blockSize, y * blockSize, blockSize, blockSize, 0.0f, 0x000000FF, kFillModeSolid);
				}
			}
		}

		// フレームの終了
		Novice::EndFrame();

		// ESCキーが押されたらループを抜ける
		if (keys[DIK_ESCAPE]) {
			break;
		}
	}


	exit = true;
	th.join();
	
	// ライブラリの終了
	Novice::Finalize();
	return 0;
}
