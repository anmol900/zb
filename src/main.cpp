#include "query5.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <chrono>

int main(int argc, char *argv[])
{

    using namespace std::chrono;

    std::string r_name, start_date, end_date, table_path, result_path;
    int num_threads;

    auto t1 = high_resolution_clock::now();

    if (!parseArgs(argc, argv, r_name, start_date, end_date, num_threads, table_path, result_path))
    {
        std::cerr << "Failed to parse command line arguments." << std::endl;
        return 1;
    }

    auto t2 = high_resolution_clock::now();
    std::cout << "Parse Args Time: " << duration<double>(t2 - t1).count() << " sec\n";

    std::vector<Customer> customer_data;
    std::vector<Orders> orders_data;
    std::vector<LineItem> lineitem_data;
    std::vector<Supplier> supplier_data;
    std::vector<Nation> nation_data;
    std::vector<Region> region_data;

    auto t3 = high_resolution_clock::now();

    if (!readTPCHData(table_path, customer_data, orders_data, lineitem_data,
                      supplier_data, nation_data, region_data))
    {
        std::cerr << "Failed to read TPCH data." << std::endl;
        return 1;
    }

    auto t4 = high_resolution_clock::now();
    std::cout << "Read Data Time: " << duration<double>(t4 - t3).count() << " sec\n";

    std::map<std::string, double> results;

    auto t5 = high_resolution_clock::now();

    if (!executeQuery5(r_name, start_date, end_date, num_threads,
                       customer_data, orders_data, lineitem_data,
                       supplier_data, nation_data, region_data, results))
    {
        std::cerr << "Failed to execute TPCH Query 5." << std::endl;
        return 1;
    }

    auto t6 = high_resolution_clock::now();
    std::cout << "Execute Query Time: " << duration<double>(t6 - t5).count() << " sec\n";

    auto t7 = high_resolution_clock::now();

    if (!outputResults(result_path, results))
    {
        std::cerr << "Failed to output results." << std::endl;
        return 1;
    }

    auto t8 = high_resolution_clock::now();
    std::cout << "Output Time: " << duration<double>(t8 - t7).count() << " sec\n";

    std::cout << "Total Execution Time: " << duration<double>(t8 - t1).count() << " sec\n";

    std::cout << "TPCH Query 5 implementation completed." << std::endl;

    return 0;
}