#include "pattern_finder.h"

static int table[PatternFinder::PatternFinder::N];

// HistoryIterator の実装
PatternFinder::HistoryIterator::HistoryIterator(const PatternFinder& pf)
    : pf(pf), remaining(pf.count) {
  // 最も古い要素の位置を計算
  // 満杯の場合：tailが最も古い要素の位置（次に上書きされる位置）
  // 満杯でない場合：(tail - count + PatternFinder::N) % PatternFinder::N が最も古い要素の位置
  if (pf.count == PatternFinder::N) {
    loc = pf.tail;
  } else {
    loc = (pf.tail - pf.count + PatternFinder::N) % PatternFinder::N;
  }
}

int PatternFinder::HistoryIterator::next() {
  if (remaining <= 0) {
    return -1;
  }
  
  int value = pf.idxHistory[loc];
  loc = (loc + 1) % PatternFinder::N;
  remaining--;
  
  return value;
}

// PatternFinder の実装
bool PatternFinder::pattern_found() const {
  // バッファが満杯でない場合はパターンチェック不可
  if (count < PatternFinder::N) {
    return false;
  }
  
  // イテレータを使って履歴を走査
  HistoryIterator it(*this);
  
  // 3つのセグメントをチェック
  for (int segment = 0; segment < 3; segment++) {
    int in_range_count = 0;  // 範囲内の値の数
    
    // 各セグメントのPatternFinder::SIZE個の値をチェック
    for (int i = 0; i < PatternFinder::SIZE; i++) {
      int value = it.next();
      
      if (segment == 1) {
        // 2番目のセグメント: 範囲外であるべき
        if (value < PatternFinder::ON_IDX_MIN || value > PatternFinder::ON_IDX_MAX) {
          in_range_count++;
        }
      } else {
        // 1番目と3番目のセグメント: 範囲内であるべき
        if (value >= PatternFinder::ON_IDX_MIN && value <= PatternFinder::ON_IDX_MAX) {
          in_range_count++;
        }
      }
    }
    
    // PatternFinder::SIZE-1個以上が条件を満たしているかチェック
    if (in_range_count < PatternFinder::SIZE - 1) {
      return false;
    }
  }
  
  return true;
}

