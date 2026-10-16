# report1.R
# Computes the same information as the DataTransformPro file report (report.html)
# for a CSV file, but exposes the results as R variables instead of HTML.
#
# Usage: Rscript report1.R [csv_file]
#
# Top-level variables: ReportCreated, Location, Rows, Columns, FileSize
# Per-column variables: <name>column (e.g. idcolumn, colorcolumn), each a list with
#   index, name, dataType and the statistics for that data type.

suppressPackageStartupMessages(library(dplyr))

args <- commandArgs(trailingOnly = TRUE)
csvFile <- if (length(args) > 0) args[1] else "/Users/smerz/dev/devdata/gen3_200.csv"

df <- read.csv(csvFile, stringsAsFactors = FALSE)

# Date columns are read as character; promote any column that parses fully as ISO dates
df <- df %>%
  mutate(across(where(is.character),
                ~ if (all(!is.na(as.Date(.x[.x != ""], optional = TRUE)))) as.Date(.x) else .x))

# ---- File summary ----
ReportCreated <- format(Sys.time(), "%d/%m/%Y %l:%M:%S %p")
Location <- normalizePath(csvFile)
Rows <- nrow(df)
Columns <- ncol(df)
FileSizeBytes <- file.size(csvFile)
FileSize <- sprintf("%.1f kB (%s bytes)", FileSizeBytes / 1024,
                    format(FileSizeBytes, big.mark = ","))

# ---- Per-column statistics ----
dataTypeOf <- function(x) {
  if (is.integer(x)) return("Integer")
  if (is.numeric(x)) return("Real")
  if (inherits(x, "Date")) return("Date")
  if (is.logical(x)) return("Boolean")
  "Character"
}

numericStats <- function(x) {
  tibble(value = x) %>%
    summarise(max = max(value, na.rm = TRUE),
              mean = mean(value, na.rm = TRUE),
              median = median(value, na.rm = TRUE),
              min = min(value, na.rm = TRUE),
              sum = sum(value, na.rm = TRUE)) %>%
    as.list()
}

characterStats <- function(x) {
  values <- tibble(value = x)
  # 5 most common values, ties broken by value descending (matches the report)
  common <- values %>%
    filter(!is.na(value)) %>%
    count(value, name = "count") %>%
    arrange(desc(count), desc(value)) %>%
    slice_head(n = 5)
  lengths <- values %>%
    filter(!is.na(value), value != "") %>%
    summarise(longest = max(nchar(value)), shortest = min(nchar(value)))
  list(NA_count = sum(is.na(x)),
       common = setNames(common$count, common$value),
       empty = sum(x == "", na.rm = TRUE),
       longest = lengths$longest,
       shortest = lengths$shortest)
}

dateStats <- function(x) {
  tibble(value = x) %>%
    summarise(NA_count = sum(is.na(value)),
              newest = max(value, na.rm = TRUE),
              oldest = min(value, na.rm = TRUE)) %>%
    as.list()
}

for (i in seq_along(df)) {
  name <- names(df)[i]
  x <- df[[i]]
  dataType <- dataTypeOf(x)
  stats <- switch(dataType,
                  Integer = numericStats(x),
                  Real = numericStats(x),
                  Date = dateStats(x),
                  characterStats(x))
  assign(paste0(name, "column"), c(list(index = i, name = name, dataType = dataType), stats))
}

# Print everything when run as a script
if (!interactive()) {
  cat("ReportCreated:", ReportCreated, "\n")
  cat("Location:", Location, "\n")
  cat("Rows:", Rows, "\n")
  cat("Columns:", Columns, "\n")
  cat("FileSize:", FileSize, "\n\n")
  for (name in names(df)) {
    var <- paste0(name, "column")
    cat("----", var, "----\n")
    col <- get(var)
    for (key in names(col)) {
      value <- col[[key]]
      text <- if (key == "common") {
        paste0('"', names(value), '" (', value, ")", collapse = "; ")
      } else {
        format(value, digits = 10, big.mark = ",")
      }
      cat(sprintf("  %-9s: %s\n", key, text))
    }
  }
}
