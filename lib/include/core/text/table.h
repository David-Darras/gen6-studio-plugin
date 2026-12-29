#pragma once

#include "common.h"

namespace core {

/**
 * @brief Reads one section of a table file (G6TB).
 *
 * A table file keeps rows of numbers and of texts. The plugin reads them
 * without a text to parse. The format, in little-endian numbers:
 * - "G6TB", the version (u16, 1) and the number of sections (u16);
 * - for each section, 40 bytes: its name (32 bytes, ended by 0), the offset
 *   of its cells (u32), its rows (u16) and its columns (u16);
 * - the cells, row after row, and the texts, each one ended by 0.
 *
 * A number cell is an s32 (kAbsent when the row does not have it). A text cell
 * is the offset of the text in the file (0 when the row does not have it).
 *
 * @code
 * core::Table table;
 * if (table.Open(GEN6_STUDIO_FOLDER u"/tables.bin", "berry_tree/trees")) {
 *   s32 values[7];
 *   for (u32 row = 0; row < table.GetRows(); row++) {
 *     if (table.GetRow(row, values, 7)) Use(values);
 *   }
 * }
 * @endcode
 */
class Table {
public:
  /// The value of a number cell that the row does not have.
  static constexpr s32 kAbsent = -2147483647 - 1;
  /// The largest file that the plugin reads, in bytes.
  static constexpr u32 kMaxFileSize = 256 * 1024;

  Table() : data_(nullptr), size_(0), offset_(0), rows_(0), columns_(0) {}
  ~Table() { delete[] data_; }
  Table(const Table&) = delete;
  Table& operator=(const Table&) = delete;

  /// Reads the file and finds the section. Returns false when the file or the
  /// section does not exist.
  bool Open(const c16* path, const c8* section);
  /// Reads the file. Select() then chooses a section.
  bool Load(const c16* path);
  u32 GetSectionCount() const;
  /// Returns the name of a section (`index` below GetSectionCount()).
  const c8* GetSectionName(u32 index) const;
  bool Select(u32 index);

  u32 GetRows() const { return rows_; }
  u32 GetColumns() const { return columns_; }
  /// Returns a number, or `fallback` when the row does not have it.
  s32 GetInt(u32 row, u32 column, s32 fallback = 0) const;
  /// Returns a text, or "" when the row does not have it. The text lives as
  /// long as the table.
  const c8* GetText(u32 row, u32 column) const;
  /// Reads the first `count` numbers of a row. Returns false when the row does
  /// not have all of them.
  bool GetRow(u32 row, s32* values, u32 count) const;

private:
  u32 GetWord(u32 row, u32 column) const;

  u8* data_;
  u32 size_;
  u32 offset_;
  u32 rows_;
  u32 columns_;
};

/**
 * @brief Makes a table file in memory.
 *
 * @code
 * core::TableWriter writer;
 * writer.BeginSection("machine/moves", 2);
 * writer.AddInt(1);
 * writer.AddInt(33);
 * writer.Save(GEN6_STUDIO_FOLDER u"/machine/moves.bin");
 * @endcode
 */
class TableWriter {
public:
  static constexpr u32 kMaxSections = 4;
  static constexpr u32 kMaxCells = 4096;
  static constexpr u32 kMaxText = 32 * 1024;

  TableWriter();
  ~TableWriter();
  TableWriter(const TableWriter&) = delete;
  TableWriter& operator=(const TableWriter&) = delete;

  /// Starts a section. The cells that follow fill its rows one after the other.
  void BeginSection(const c8* name, u32 columns);
  void AddInt(s32 value);
  void AddText(const c8* text);

  u32 GetSectionCount() const { return section_count_; }
  /// Writes the file in `buffer`. Returns its size, or 0 when it does not fit
  /// or when a limit was passed.
  u32 Build(void* buffer, u32 capacity) const;
  /// Writes the file. A file without a section is removed.
  bool Save(const c16* path) const;

private:
  struct Section {
    c8 name[32];
    u32 first;
    u32 count;
    u32 columns;
  };

  void Add(u32 value, bool is_text);

  Section sections_[kMaxSections];
  u32 section_count_;
  u32* cells_;
  u8* is_text_;
  c8* text_;
  u32 cell_count_;
  u32 text_size_;
  bool is_full_;
};

} // namespace core
