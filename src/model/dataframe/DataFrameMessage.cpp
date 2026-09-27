#include "DataFrameMessage.h"

namespace dtp {

DataFrameMessage::DataFrameMessage(const DataFramePtr& df) : _dataFrame(df) {
    setId(DATAFRAME_MESSAGE);
}

LoadNewDataFrameMessage::LoadNewDataFrameMessage() : Message(LOAD_NEW_DATAFRAME_MESSAGE) {
}

DataFramePtr DataFrameMessage::dataFrame() const {
    return _dataFrame;
}

LoadDataFrameMessage::LoadDataFrameMessage(const DataFramePtr& df) : DataFrameMessage(df) {
    setId(LOAD_DATAFRAME_MESSAGE);
}

DataFrameLoadedMessage::DataFrameLoadedMessage(const DataFramePtr& df) : DataFrameMessage(df) {
    setId(DATAFRAME_LOADED_MESSAGE);
}

ColumnSelectedMessage::ColumnSelectedMessage(const DataFramePtr& df, size32 column) : DataFrameMessage(df), _column(column) {
    setId(COLUMN_SELECTED_MESSAGE);
}

DataFrameDeletedMessage::DataFrameDeletedMessage(const Id& dataframe) : Message(DATAFRAME_DELETED_MESSAGE), _dataframe(dataframe) {
}

const Id& DataFrameDeletedMessage::dataFrame() const {
    return _dataframe;
}

DataFramePrepareDeleteMessage::DataFramePrepareDeleteMessage(const Id& dataframe) : Message(DATAFRAME_PREPARE_DELETE_MESSAGE), _dataframe(dataframe) {
}

const Id& DataFramePrepareDeleteMessage::dataFrame() const {
    return _dataframe;
}

size32 ColumnSelectedMessage::column() const {
    return _column;
}

}  // namespace dtp
