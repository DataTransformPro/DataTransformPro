#ifndef DTP_DATAFRAMEMESSAGE_H
#define DTP_DATAFRAMEMESSAGE_H
#include "DataFrame.h"
#include "core/Message.h"
#include "core/MessageTypes.h"
#include "math/Math.h"

namespace dtp {

/**
 * All messages where a DataFrame is impacted
 */
class DataFrameMessage : public Message {
   protected:
    DataFramePtr _dataFrame;

   public:
    explicit DataFrameMessage(const DataFramePtr& df);

    ~DataFrameMessage() override = default;

    DataFramePtr dataFrame() const;

    static constexpr unsigned typeID = DATAFRAME_MESSAGE;

    DataFrameMessage(const DataFrameMessage&) = delete;

    DataFrameMessage(DataFrameMessage&&) = delete;

    DataFrameMessage& operator=(const DataFrameMessage&) = delete;

    DataFrameMessage& operator=(DataFrameMessage&&) = delete;
};

// published for DF already deleted
class DataFrameDeletedMessage : public Message {
    Id _dataframe;

   public:
    explicit DataFrameDeletedMessage(const Id& dataframe);

    ~DataFrameDeletedMessage() override = default;

    const Id& dataFrame() const;

    static constexpr unsigned typeID = DATAFRAME_DELETED_MESSAGE;

    DataFrameDeletedMessage(const DataFrameDeletedMessage&) = delete;

    DataFrameDeletedMessage(DataFrameDeletedMessage&&) = delete;

    DataFrameDeletedMessage& operator=(const DataFrameDeletedMessage&) = delete;

    DataFrameDeletedMessage& operator=(DataFrameDeletedMessage&&) = delete;
};

// published for DF to be deleted
class DataFramePrepareDeleteMessage : public Message {
    Id _dataframe;

   public:
    explicit DataFramePrepareDeleteMessage(const Id& dataframe);

    ~DataFramePrepareDeleteMessage() override = default;

    const Id& dataFrame() const;

    static constexpr unsigned typeID = DATAFRAME_PREPARE_DELETE_MESSAGE;

    DataFramePrepareDeleteMessage(const DataFramePrepareDeleteMessage&) = delete;

    DataFramePrepareDeleteMessage(DataFramePrepareDeleteMessage&&) = delete;

    DataFramePrepareDeleteMessage& operator=(const DataFramePrepareDeleteMessage&) = delete;

    DataFramePrepareDeleteMessage& operator=(DataFramePrepareDeleteMessage&&) = delete;
};

// menu click click or action initiated
class LoadNewDataFrameMessage : public Message {
   public:
    LoadNewDataFrameMessage();

    ~LoadNewDataFrameMessage() override = default;

    static constexpr unsigned typeID = LOAD_NEW_DATAFRAME_MESSAGE;

    LoadNewDataFrameMessage(const LoadNewDataFrameMessage&) = delete;

    LoadNewDataFrameMessage(LoadNewDataFrameMessage&&) = delete;

    LoadNewDataFrameMessage& operator=(const LoadNewDataFrameMessage&) = delete;

    LoadNewDataFrameMessage& operator=(LoadNewDataFrameMessage&&) = delete;
};

class LoadDataFrameMessage final : public DataFrameMessage {
   public:
    explicit LoadDataFrameMessage(const DataFramePtr& df);

    ~LoadDataFrameMessage() override = default;

    static constexpr unsigned typeID = LOAD_DATAFRAME_MESSAGE;

    LoadDataFrameMessage(const LoadDataFrameMessage&) = delete;

    LoadDataFrameMessage(LoadDataFrameMessage&&) = delete;

    LoadDataFrameMessage& operator=(const LoadDataFrameMessage&) = delete;

    LoadDataFrameMessage& operator=(LoadDataFrameMessage&&) = delete;
};

// still going

// load complete
class DataFrameLoadedMessage final : public DataFrameMessage {
   public:
    explicit DataFrameLoadedMessage(const DataFramePtr& df);

    ~DataFrameLoadedMessage() override = default;

    static constexpr unsigned typeID = DATAFRAME_LOADED_MESSAGE;

    DataFrameLoadedMessage(const DataFrameLoadedMessage&) = delete;

    DataFrameLoadedMessage(DataFrameLoadedMessage&&) = delete;

    DataFrameLoadedMessage& operator=(const DataFrameLoadedMessage&) = delete;

    DataFrameLoadedMessage& operator=(DataFrameLoadedMessage&&) = delete;
};

// single column selected
class ColumnSelectedMessage final : public DataFrameMessage {
    size32 _column = DTP_SIZE32_UNDEFINED;

   public:
    ColumnSelectedMessage(const DataFramePtr& df, size32 column);

    ~ColumnSelectedMessage() override = default;

    size32 column() const;

    static constexpr unsigned typeID = COLUMN_SELECTED_MESSAGE;

    ColumnSelectedMessage(const ColumnSelectedMessage&) = delete;

    ColumnSelectedMessage(ColumnSelectedMessage&&) = delete;

    ColumnSelectedMessage& operator=(const ColumnSelectedMessage&) = delete;

    ColumnSelectedMessage& operator=(ColumnSelectedMessage&&) = delete;
};

}  // namespace dtp

#endif
