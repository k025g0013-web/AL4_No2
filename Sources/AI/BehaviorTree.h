#pragma once

#include <functional>
#include <memory>
#include <utility>
#include <vector>

// 小さなビヘイビアツリー
//
// 毎フレーム、根(ルート)の Tick() を呼ぶ。各ノードは
//   kSuccess : 成功(完了)
//   kFailure : 失敗
//   kRunning : 実行中(次のフレームも続きから実行する)
// のどれかを返す。
namespace BT {

enum class Status {
	kSuccess,
	kFailure,
	kRunning,
};

class Node {
public:
	virtual ~Node() = default;
	virtual Status Tick() = 0;
	virtual void Reset() {} // 状態を最初に戻す(中断されたときなど)
};

using NodePtr = std::unique_ptr<Node>;

// ---------------------------------------------------------------
// 葉ノード
// ---------------------------------------------------------------

// 条件:true なら成功、false なら失敗
class Condition : public Node {
public:
	explicit Condition(std::function<bool()> func) : func_(std::move(func)) {}

	Status Tick() override {
		return func_() ? Status::kSuccess : Status::kFailure;
	}

private:
	std::function<bool()> func_;
};

// 行動:関数が返した状態をそのまま返す
class Action : public Node {
public:
	explicit Action(std::function<Status()> func) : func_(std::move(func)) {}

	Status Tick() override {
		return func_();
	}

private:
	std::function<Status()> func_;
};

// 待機:指定フレームの間 Running を返し、経過したら成功する
class Wait : public Node {
public:
	explicit Wait(int frames) : frames_(frames) {}

	Status Tick() override {
		if (++timer_ >= frames_) {
			timer_ = 0;
			return Status::kSuccess;
		}
		return Status::kRunning;
	}

	void Reset() override {
		timer_ = 0;
	}

private:
	int frames_ = 0;
	int timer_ = 0;
};

// ---------------------------------------------------------------
// 複合ノード
// ---------------------------------------------------------------

class Composite : public Node {
public:
	void Add(NodePtr child) {
		children_.push_back(std::move(child));
	}

protected:
	std::vector<NodePtr> children_;
};

// シーケンス:子を順番に実行し、全部成功したら成功。1つでも失敗したら失敗
class Sequence : public Composite {
public:
	Status Tick() override {
		while (current_ < children_.size()) {
			const Status status = children_[current_]->Tick();

			if (status == Status::kRunning) {
				return Status::kRunning;
			}
			if (status == Status::kFailure) {
				Reset();
				return Status::kFailure;
			}
			++current_;
		}

		Reset();
		return Status::kSuccess;
	}

	void Reset() override {
		current_ = 0;
		for (auto &child : children_) {
			child->Reset();
		}
	}

private:
	size_t current_ = 0;
};

// セレクター:先頭の子から順に試し、最初に失敗しなかった子の結果を返す
// 毎フレーム先頭から評価し直すので、優先度の高い子(フェーズ切り替えなど)が
// 成立したら、実行中だった別の子を中断して切り替わる
class Selector : public Composite {
public:
	Status Tick() override {
		for (size_t i = 0; i < children_.size(); ++i) {
			const Status status = children_[i]->Tick();
			if (status == Status::kFailure) {
				continue;
			}

			// 別の子へ切り替わったら、それまで実行中だった子を中断する
			if (running_ != kNone && running_ != static_cast<int>(i)) {
				children_[running_]->Reset();
			}
			running_ = (status == Status::kRunning) ? static_cast<int>(i) : kNone;
			return status;
		}

		// すべて失敗
		if (running_ != kNone) {
			children_[running_]->Reset();
			running_ = kNone;
		}
		return Status::kFailure;
	}

	void Reset() override {
		running_ = kNone;
		for (auto &child : children_) {
			child->Reset();
		}
	}

private:
	static constexpr int kNone = -1;
	int running_ = kNone;
};

// ---------------------------------------------------------------
// デコレーター
// ---------------------------------------------------------------

// 繰り返し:子を count 回成功させたら成功。子が失敗したら失敗
class Repeat : public Node {
public:
	Repeat(int count, NodePtr child) : count_(count), child_(std::move(child)) {}

	Status Tick() override {
		const Status status = child_->Tick();

		if (status == Status::kRunning) {
			return Status::kRunning;
		}
		if (status == Status::kFailure) {
			Reset();
			return Status::kFailure;
		}

		if (++done_ >= count_) {
			Reset();
			return Status::kSuccess;
		}
		return Status::kRunning;
	}

	void Reset() override {
		done_ = 0;
		child_->Reset();
	}

private:
	int count_ = 1;
	int done_ = 0;
	NodePtr child_;
};

// ---------------------------------------------------------------
// ツリーを組み立てるための補助関数
// ---------------------------------------------------------------

template <class... Children>
NodePtr MakeSequence(Children... children) {
	auto node = std::make_unique<Sequence>();
	(node->Add(std::move(children)), ...);
	return node;
}

template <class... Children>
NodePtr MakeSelector(Children... children) {
	auto node = std::make_unique<Selector>();
	(node->Add(std::move(children)), ...);
	return node;
}

inline NodePtr MakeCondition(std::function<bool()> func) {
	return std::make_unique<Condition>(std::move(func));
}

// 関数を1回実行して、すぐ成功する行動
inline NodePtr MakeDo(std::function<void()> func) {
	return std::make_unique<Action>([func = std::move(func)]() {
		func();
		return Status::kSuccess;
	});
}

inline NodePtr MakeWait(int frames) {
	return std::make_unique<Wait>(frames);
}

inline NodePtr MakeRepeat(int count, NodePtr child) {
	return std::make_unique<Repeat>(count, std::move(child));
}

} // namespace BT
