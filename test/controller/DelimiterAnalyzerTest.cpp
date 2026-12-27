#include <QtCore/qtextstream.h>
#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <map>

#include "catch2/internal/catch_stdstreams.hpp"
#include "../../src/controller/DelimiterAnalyzer.h"

using namespace dtp;

TEST_CASE("comma", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge,57,blue"));
    data.push_back(std::string("edward,32,black"));
    data.push_back(std::string("millhouselongname,54,black"));

    DelimiterAnalyzer da(data);
    da.analyzeSimply(false);

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 1);
    REQUIRE(candidates[0] == ',');
}

TEST_CASE("comma quotes", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("\"serge\",57,\"blue\""));
    data.push_back(std::string("\"edward\",32,\"black\""));
    data.push_back(std::string("\"millhouselongname\",54,\"black\""));

    DelimiterAnalyzer da(data);
    da.analyzeSimply();

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 1);
    REQUIRE(candidates[0] == ',');
}

TEST_CASE("comma CoMutCNV", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(
        std::string("\"PIK3CA\",BRCA,oncogene,0.283819628647215,377,0.556916890080429,2.61656836461126,50.3766578249337,72.4429708222812,"
                    "123.143236074271,0.348677002505074,1.01943594527047e-36,0.113096682336408,4.82580570112288e-13,2.8442262873046e-34"));
    data.push_back(
        std::string("\"BRAF\",SKCM,oncogene,0.870967741935484,217,0.607264150943396,2.56844339622642,45.3502304147465,53.6912442396313,99."
                    "3410138248848,0.44792784400711,5.80897935651589e-28,0.0857723696944214,0.00202634182085898,8.10352620233967e-26"));
    data.push_back(
        std::string("\"NRAS\",SKCM,oncogene,0.413793103448276,116,0.709478260869565,2.44886956521739,93.9051724137931,95.1465517241379,189."
                    "405172413793,0.486321062287583,9.28120220558016e-16,0.0967826649357914,0.00145891889811119,2.58945541535686e-14"));

    DelimiterAnalyzer da(data, CSV_EXTENSION);
    da.analyzeSimply(false);

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 1);
    REQUIRE(find(candidates.begin(), candidates.end(), ',') != candidates.end());
}

TEST_CASE("tab", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge\t57\tvermillion"));
    data.push_back(std::string("edward\t32\tblack"));
    data.push_back(std::string("millhouselongname\t54\tblack"));

    DelimiterAnalyzer da(data);
    da.analyzeSimply(false);

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 1);
    REQUIRE(candidates[0] == '\t');
}

TEST_CASE("pipe", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge|57|vermillion"));
    data.push_back(std::string("edward|32|black"));
    data.push_back(std::string("frederickpaul|62|green"));
    data.push_back(std::string("millhouselongname|54|realblack"));

    DelimiterAnalyzer da(data);
    da.analyzeSimply(false);

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 1);
    REQUIRE(candidates[0] == '|');
}

TEST_CASE("real tab", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    // skip header
    // data.push_back(std::string("\"gene\",\"cancer\",\"gene_type\",\"CNV\",\"mutation_count\",\"purity\",\"ploidy\",\"t_alt_count\",\"t_ref_count\",\"t_depth\",\"dna_vaf\",\"p_value_raw\",\"cnv_coeff\",\"p_cnv\",\"p_value\""));
    data.push_back(std::string("TCGA-OR-A5J1-01	TCGA-OR-A5J1-01A-11D-A29H-01	called	0.9	2.0	0.0	9.0	0.9	0.02	new"));
    data.push_back(std::string("TCGA-OR-A5JE-01	TCGA-OR-A5JE-01A-11D-A29H-01	called	0.72	3.32	1.0	17.0	0.81	0.09	new"));
    data.push_back(std::string("TCGA-BL-A13J-01	TCGA-BL-A13J-01A-11D-A273-01	called	0.56	3.59	2.0	21.0	0.7	0.21	new"));

    DelimiterAnalyzer da(data, TSV_EXTENSION);
    da.analyzeSimply(false);

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 1);
    REQUIRE(find(candidates.begin(), candidates.end(), '\t') != candidates.end());
}

TEST_CASE("single column - no field delimiter", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge"));
    data.push_back(std::string("edward"));
    data.push_back(std::string("millhouselongname"));
    data.push_back(std::string("65"));
    data.push_back(std::string("12"));

    DelimiterAnalyzer da(data);
    da.analyzeSimply(false);

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 1);
    REQUIRE(candidates.at(0) == ',');
}

TEST_CASE("real tsv file", "[DelimiterAnalyzer]") {
    const std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "sample_1.tsv";
    const std::vector<std::string> data = sampleFile(path, 4);
    DelimiterAnalyzer da(data);
    da.analyzeSimply(true);

    auto candidates = da.delimiters();
    REQUIRE(candidates.size() == 4);
    REQUIRE(find(candidates.begin(), candidates.end(), '\t') != candidates.end());
    REQUIRE(find(candidates.begin(), candidates.end(), '-') != candidates.end());
    REQUIRE(find(candidates.begin(), candidates.end(), '.') != candidates.end());
    REQUIRE(find(candidates.begin(), candidates.end(), '_') != candidates.end());
}

TEST_CASE("date columns - same format", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge,2023-02-25"));
    data.push_back(std::string("edward,2024-03-26"));
    data.push_back(std::string("bill,2025-04-27"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    REQUIRE(da.isDateColumn(0) == false);
    REQUIRE(da.isDateColumn(1) == true);
    std::vector<std::string> formats = da.columnDateFormats(1);

    REQUIRE(formats.size() == 1);
    REQUIRE(formats[0] == "yyyy-MM-dd");
}

TEST_CASE("date columns - multiple formats", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge,2023-02-25"));
    data.push_back(std::string("edward,2024/03/26"));
    data.push_back(std::string("bill,23/12/2024"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    REQUIRE(da.isDateColumn(0) == false);
    REQUIRE(da.isDateColumn(1) == true);
    std::vector<std::string> formats = da.columnDateFormats(1);

    REQUIRE(formats.size() == 3);
    REQUIRE(formats[0] == "dd/MM/yyyy");
    REQUIRE(formats[1] == "yyyy-MM-dd");
    REQUIRE(formats[2] == "yyyy/MM/dd");
}

TEST_CASE("analyzeFully", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge,2023-02-25"));
    data.push_back(std::string("edward,2024/03/26"));
    data.push_back(std::string("bill,23/12/2024"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    REQUIRE(da.isDateColumn(0) == false);
    REQUIRE(da.isDateColumn(1) == true);
    std::vector<std::string> formats = da.columnDateFormats(1);

    REQUIRE(formats.size() == 3);
    REQUIRE(formats[0] == "dd/MM/yyyy");
    REQUIRE(formats[1] == "yyyy-MM-dd");
    REQUIRE(formats[2] == "yyyy/MM/dd");
}

TEST_CASE("column data", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge,2023-02-25"));
    data.push_back(std::string("edward ,2024/03/26"));
    data.push_back(std::string("bill,23/12/2024"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    std::vector<std::string> col1 = da.columnValues(0);
    REQUIRE(col1.size() == 3);
    REQUIRE(col1[0] == "serge");
    REQUIRE(col1[1] == "edward");
    REQUIRE(col1[2] == "bill");
}

TEST_CASE("column data - missing row", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge,32,    blue"));
    data.push_back(std::string("edward,44"));
    data.push_back(std::string("bill,12, yellow"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    std::vector<std::string> col1 = da.columnValues(2);
    REQUIRE(col1.size() == 2);
    REQUIRE(col1[0] == "blue");
    REQUIRE(col1[1] == "yellow");
}

TEST_CASE("column data - bad index", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge,32,blue"));
    data.push_back(std::string("edward,44"));
    data.push_back(std::string("bill,12,yellow"));

    DelimiterAnalyzer da(data);
    da.analyzeFully();

    std::vector<std::string> col1 = da.columnValues(100);
    REQUIRE(col1.empty() == true);
}

// Known bug: DelimiterAnalyzer currently treats 4-digit numbers as dates. [!shouldfail] keeps the
// suite green until it's fixed - then Catch2 reports this case as failing; remove the tag.
TEST_CASE("4 digit number not a date", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("serge, 1111"));
    data.push_back(std::string("edward,2222"));
    data.push_back(std::string("bill, 2412"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    REQUIRE(da.isDateColumn(1) == false);
}

TEST_CASE("handle header", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("name,age,colour"));
    data.push_back(std::string("serge,57,blue"));
    data.push_back(std::string("edward,32,black"));
    data.push_back(std::string("tim,54,black"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(true);

    std::vector<std::string> col0 = da.columnValues(0);

    REQUIRE(col0.size() == 3);
    REQUIRE(col0[0] == "serge");
    REQUIRE(col0[1] == "edward");
    REQUIRE(col0[2] == "tim");
}

// Regression: with no sample lines, computing "expectedFreqDelim" as _lines.size() - 1 used to
// underflow (size_t 0 - 1) before narrowing into an int. No candidate delimiters should be
// found and neither call should crash or produce a bogus delimiter list.
TEST_CASE("analyzeSimply - empty input does not underflow", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;

    DelimiterAnalyzer da(data);
    da.analyzeSimply(false);

    REQUIRE(da.delimiters().empty());
}

TEST_CASE("analyzeFully - empty input does not underflow", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    REQUIRE(da.delimiters().empty());
    REQUIRE(da.columns().empty());
}

// header-only input: analyzeSimply skips the single line as a header before counting
// frequencies, so no data lines remain when expectedFreqDelim is computed
TEST_CASE("analyzeSimply - header-only input does not underflow", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("name,age,colour"));

    DelimiterAnalyzer da(data);
    da.analyzeSimply(true);

    REQUIRE(da.isEmptyFile());
    REQUIRE(da.delimiters().empty());
}

TEST_CASE("analyzeFully - header-only input does not underflow", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("name,age,colour"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(true);

    REQUIRE(da.isEmptyFile());
    REQUIRE(da.delimiters().empty());
}

// analyzeSimply must record hasHeader, otherwise isEmptyFile() uses the default (true)
// and treats the single data line as a header
TEST_CASE("analyzeSimply - one line without header is not empty", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("bob,42,red"));

    DelimiterAnalyzer da(data);
    da.analyzeSimply(false);

    REQUIRE_FALSE(da.isEmptyFile());
}

// FileController re-analyzes a one-line file without a header so it is not rejected as empty
TEST_CASE("analyzeFully - one line without header is not empty", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("bob,42,red"));

    DelimiterAnalyzer da(data);
    da.analyzeFully(false);

    REQUIRE_FALSE(da.isEmptyFile());
    REQUIRE_FALSE(da.hasHeader());
    REQUIRE(da.chosenDelimiter() == ",");
    REQUIRE(da.columns().size() == 3);
    // kept so the dialog can show real names if the user marks the line as a header
    REQUIRE(da.firstLine() == std::vector<std::string>{"bob", "42", "red"});
}

TEST_CASE("setDelimiter re-parses the sample with the new delimiter", "[DelimiterAnalyzer]") {
    std::vector<std::string> data;
    data.push_back(std::string("name;born,place"));
    data.push_back(std::string("serge;2023-02-25,x"));
    data.push_back(std::string("edward;2024-03-26,y"));
    data.push_back(std::string("bill;2025-04-27,z"));

    DelimiterAnalyzer da(data, "txt");
    da.analyzeFully(true);
    REQUIRE(std::ranges::find(da.delimiters(), ';') != da.delimiters().end());
    REQUIRE(da.chosenDelimiter() == ",");
    REQUIRE(da.columns().size() == 2);
    REQUIRE(da.isDateColumn(1) == false);

    da.setDelimiter(';');
    REQUIRE(da.chosenDelimiter() == ";");
    REQUIRE(da.columns().size() == 2);
    REQUIRE(da.firstLine() == std::vector<std::string>{"name", "born,place"});
    REQUIRE(da.columnValues(0) == std::vector<std::string>{"serge", "edward", "bill"});
    REQUIRE(da.isDateColumn(0) == false);
}
