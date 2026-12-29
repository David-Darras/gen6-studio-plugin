#include "core/text/table.h"

#include <cstring>

#include "system/native/file.h"

namespace core {
namespace {
constexpr u32 kHeaderSize = 8;
constexpr u32 kEntrySize = 40;
constexpr u32 kNameSize = 32;
constexpr u16 kVersion = 1;

u32 Read16(const u8* at) { return at[0] | (at[1] << 8); }
u32 Read32(const u8* at) { return Read16(at) | (Read16(at + 2) << 16); }

void Write16(u8* at, u32 value) {
  at[0] = static_cast<u8>(value);
  at[1] = static_cast<u8>(value >> 8);
}

void Write32(u8* at, u32 value) {
  Write16(at, value);
  Write16(at + 2, value >> 16);
}
} // namespace

bool Table::Open(const c16* path, const c8* section) {
  if (!Load(path)) return false;
  for (u32 i = 0; i < GetSectionCount(); i++) {
    if (std::strncmp(GetSectionName(i), section, kNameSize) == 0) return Select(i);
  }
  return false;
}

bool Table::Load(const c16* path) {
  delete[] data_;
  data_ = nullptr;
  size_ = rows_ = columns_ = 0;
  // The system gives no size: a buffer that the file fills is too small.
  u32 capacity = 4 * 1024;
  while (true) {
    // One more byte: the last text is always ended.
    data_ = new u8[capacity + 1];
    if (data_ == nullptr) return false;  // The heap is full.
    size_ = sys::File::ReadAll(path, data_, capacity);
    if (size_ < capacity) break;
    delete[] data_;
    data_ = nullptr;
    if (capacity >= kMaxFileSize) return false;
    capacity *= 2;
  }
  data_[size_] = 0;
  if (size_ < kHeaderSize || std::memcmp(data_, "G6TB", 4) != 0 ||
      Read16(data_ + 4) != kVersion) {
    return false;
  }
  return kHeaderSize + Read16(data_ + 6) * kEntrySize <= size_;
}

u32 Table::GetSectionCount() const {
  return data_ != nullptr && size_ >= kHeaderSize ? Read16(data_ + 6) : 0;
}

const c8* Table::GetSectionName(u32 index) const {
  return reinterpret_cast<const c8*>(data_ + kHeaderSize + index * kEntrySize);
}

bool Table::Select(u32 index) {
  rows_ = columns_ = 0;
  if (index >= GetSectionCount()) return false;
  const u8* entry = data_ + kHeaderSize + index * kEntrySize;
  const u32 offset = Read32(entry + kNameSize);
  const u32 rows = Read16(entry + kNameSize + 4);
  const u32 columns = Read16(entry + kNameSize + 6);
  if (offset > size_ || static_cast<u64>(rows) * columns * 4 > size_ - offset) {
    return false;
  }
  offset_ = offset;
  rows_ = rows;
  columns_ = columns;
  return true;
}

u32 Table::GetWord(u32 row, u32 column) const {
  return Read32(data_ + offset_ + 4 * (row * columns_ + column));
}

s32 Table::GetInt(u32 row, u32 column, s32 fallback) const {
  if (row >= rows_ || column >= columns_) return fallback;
  const s32 value = static_cast<s32>(GetWord(row, column));
  return value == kAbsent ? fallback : value;
}

const c8* Table::GetText(u32 row, u32 column) const {
  if (row >= rows_ || column >= columns_) return "";
  const u32 at = GetWord(row, column);
  if (at == 0 || at >= size_) return "";
  return reinterpret_cast<const c8*>(data_ + at);
}

bool Table::GetRow(u32 row, s32* values, u32 count) const {
  if (row >= rows_ || count > columns_) return false;
  for (u32 i = 0; i < count; i++) {
    values[i] = static_cast<s32>(GetWord(row, i));
    if (values[i] == kAbsent) return false;
  }
  return true;
}

TableWriter::TableWriter()
    : section_count_(0), cells_(new u32[kMaxCells]), is_text_(new u8[kMaxCells]),
      text_(new c8[kMaxText]), cell_count_(0), text_size_(0),
      // A full heap: the writer writes nothing.
      is_full_(cells_ == nullptr || is_text_ == nullptr || text_ == nullptr) {}

TableWriter::~TableWriter() {
  delete[] cells_;
  delete[] is_text_;
  delete[] text_;
}

void TableWriter::BeginSection(const c8* name, u32 columns) {
  if (section_count_ >= kMaxSections) {
    is_full_ = true;
    return;
  }
  Section& section = sections_[section_count_++];
  std::memset(section.name, 0, sizeof(section.name));
  std::strncpy(section.name, name, sizeof(section.name) - 1);
  section.first = cell_count_;
  section.count = 0;
  section.columns = columns;
}

void TableWriter::Add(u32 value, bool is_text) {
  if (is_full_ || section_count_ == 0 || cell_count_ >= kMaxCells) {
    is_full_ = true;
    return;
  }
  cells_[cell_count_] = value;
  is_text_[cell_count_] = is_text ? 1 : 0;
  cell_count_++;
  sections_[section_count_ - 1].count++;
}

void TableWriter::AddInt(s32 value) { Add(static_cast<u32>(value), false); }

void TableWriter::AddText(const c8* text) {
  const u32 length = std::strlen(text) + 1;
  if (is_full_ || text_size_ + length > kMaxText) {
    is_full_ = true;
    return;
  }
  std::memcpy(text_ + text_size_, text, length);
  Add(text_size_, true);
  text_size_ += length;
}

u32 TableWriter::Build(void* buffer, u32 capacity) const {
  if (is_full_) return 0;
  const u32 cells_at = kHeaderSize + section_count_ * kEntrySize;
  const u32 text_at = cells_at + cell_count_ * 4;
  const u32 size = text_at + text_size_;
  if (size > capacity) return 0;
  u8* out = static_cast<u8*>(buffer);
  std::memcpy(out, "G6TB", 4);
  Write16(out + 4, kVersion);
  Write16(out + 6, section_count_);
  for (u32 i = 0; i < section_count_; i++) {
    const Section& section = sections_[i];
    u8* entry = out + kHeaderSize + i * kEntrySize;
    std::memcpy(entry, section.name, kNameSize);
    Write32(entry + kNameSize, cells_at + section.first * 4);
    Write16(entry + kNameSize + 4,
            section.columns == 0 ? 0 : section.count / section.columns);
    Write16(entry + kNameSize + 6, section.columns);
  }
  for (u32 i = 0; i < cell_count_; i++) {
    Write32(out + cells_at + i * 4,
            is_text_[i] != 0 ? text_at + cells_[i] : cells_[i]);
  }
  std::memcpy(out + text_at, text_, text_size_);
  return size;
}

bool TableWriter::Save(const c16* path) const {
  if (section_count_ == 0) {
    sys::File::Delete(path);
    return true;
  }
  const u32 capacity = kHeaderSize + kMaxSections * kEntrySize +
                       kMaxCells * 4 + kMaxText;
  u8* buffer = new u8[capacity];
  if (buffer == nullptr) return false;
  const u32 size = Build(buffer, capacity);
  bool is_written = false;
  if (size != 0) {
    sys::File file(path, true);
    if (file.IsOpen()) {
      file.Write(buffer, size);
      is_written = true;
    }
  }
  delete[] buffer;
  return is_written;
}

} // namespace core
