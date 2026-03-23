#include "query5.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <algorithm>
#include <thread>
#include <unordered_map>

inline void split(const std::string &line, std::vector<std::string> &tokens)
{
    tokens.clear();
    size_t start = 0, end;

    while ((end = line.find('|', start)) != std::string::npos)
    {
        tokens.emplace_back(line.substr(start, end - start));
        start = end + 1;
    }
}
bool readTPCHData(
    const std::string &path,
    std::vector<Customer> &customers,
    std::vector<Orders> &orders,
    std::vector<LineItem> &lineitems,
    std::vector<Supplier> &suppliers,
    std::vector<Nation> &nations,
    std::vector<Region> &regions)
{
    std::ifstream file;
    std::string line;
    std::vector<std::string> tokens;

    customers.reserve(200000);
    orders.reserve(2000000);
    lineitems.reserve(6000000);
    suppliers.reserve(100000);
    nations.reserve(100);
    regions.reserve(10);

    // CUSTOMER
    file.open(path + "/customer.tbl");
    while (std::getline(file, line))
    {
        split(line, tokens);
        customers.push_back({std::stoi(tokens[0]),
                             std::stoi(tokens[3])});
    }
    file.close();

    // ORDERS
    file.open(path + "/orders.tbl");
    while (std::getline(file, line))
    {
        split(line, tokens);
        orders.push_back({std::stoi(tokens[0]),
                          std::stoi(tokens[1]),
                          tokens[4]});
    }
    file.close();

    // LINEITEM
    file.open(path + "/lineitem.tbl");
    while (std::getline(file, line))
    {
        split(line, tokens);
        lineitems.push_back({std::stoi(tokens[0]),
                             std::stoi(tokens[2]),
                             std::stod(tokens[5]),
                             std::stod(tokens[6])});
    }
    file.close();

    // SUPPLIER
    file.open(path + "/supplier.tbl");
    while (std::getline(file, line))
    {
        split(line, tokens);
        suppliers.push_back({std::stoi(tokens[0]),
                             std::stoi(tokens[3])});
    }
    file.close();

    // NATION
    file.open(path + "/nation.tbl");
    while (std::getline(file, line))
    {
        split(line, tokens);
        nations.push_back({std::stoi(tokens[0]),
                           std::stoi(tokens[2]),
                           tokens[1]});
    }
    file.close();

    // REGION
    file.open(path + "/region.tbl");
    while (std::getline(file, line))
    {
        split(line, tokens);
        regions.push_back({std::stoi(tokens[0]),
                           tokens[1]});
    }
    file.close();

    return true;
}

bool parseArgs(int argc, char *argv[], std::string &r_name, std::string &start_date, std::string &end_date, int &num_threads, std::string &table_path, std::string &result_path)
{

    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];

        if (arg == "--r_name")
            r_name = argv[++i];
        else if (arg == "--start_date")
            start_date = argv[++i];
        else if (arg == "--end_date")
            end_date = argv[++i];
        else if (arg == "--threads")
            num_threads = std::stoi(argv[++i]);
        else if (arg == "--table_path")
            table_path = argv[++i];
        else if (arg == "--result_path")
            result_path = argv[++i];
    }

    return !(r_name.empty() || start_date.empty() || end_date.empty() ||
             table_path.empty() || result_path.empty() || num_threads <= 0);
}

bool executeQuery5(
    const std::string &r_name,
    const std::string &start_date,
    const std::string &end_date,
    int num_threads,
    const std::vector<Customer> &customers,
    const std::vector<Orders> &orders,
    const std::vector<LineItem> &lineitems,
    const std::vector<Supplier> &suppliers,
    const std::vector<Nation> &nations,
    const std::vector<Region> &regions,
    std::map<std::string, double> &results)
{

    int region_key = -1;
    for (const auto &r : regions)
    {
        if (r.name == r_name)
        {
            region_key = r.regionkey;
            break;
        }
    }
    if (region_key == -1)
        return false;

    std::unordered_map<int, std::string> nation_map;
    for (const auto &n : nations)
    {
        if (n.regionkey == region_key)
        {
            nation_map[n.nationkey] = n.name;
        }
    }

    std::unordered_map<int, int> supplier_nation;
    for (const auto &s : suppliers)
    {
        if (nation_map.count(s.nationkey))
        {
            supplier_nation[s.suppkey] = s.nationkey;
        }
    }

    std::unordered_map<int, int> customer_nation;
    for (const auto &c : customers)
    {
        if (nation_map.count(c.nationkey))
        {
            customer_nation[c.custkey] = c.nationkey;
        }
    }

    std::unordered_map<int, int> order_customer;
    for (const auto &o : orders)
    {
        if (o.orderdate >= start_date && o.orderdate < end_date)
        {
            if (customer_nation.count(o.custkey))
            {
                order_customer[o.orderkey] = o.custkey;
            }
        }
    }

    std::vector<std::map<std::string, double>> local_results(num_threads);

    auto worker = [&](int tid, int start, int end)
    {
        for (int i = start; i < end; i++)
        {
            const auto &l = lineitems[i];

            if (!order_customer.count(l.orderkey))
                continue;
            if (!supplier_nation.count(l.suppkey))
                continue;

            int custkey = order_customer[l.orderkey];
            int nationkey = supplier_nation[l.suppkey];

            if (customer_nation[custkey] != nationkey)
                continue;

            double revenue = l.extendedprice * (1.0 - l.discount);
            std::string nation_name = nation_map[nationkey];

            local_results[tid][nation_name] += revenue;
        }
    };

    int chunk = lineitems.size() / num_threads;
    std::vector<std::thread> threads;

    for (int t = 0; t < num_threads; t++)
    {
        int start = t * chunk;
        int end = (t == num_threads - 1) ? lineitems.size() : start + chunk;

        threads.emplace_back(worker, t, start, end);
    }

    for (auto &th : threads)
        th.join();

    for (auto &local : local_results)
    {
        for (auto &p : local)
        {
            results[p.first] += p.second;
        }
    }

    return true;
}

// Function to output results to the specified path
bool outputResults(const std::string &result_path,
                   const std::map<std::string, double> &results)
{
    std::ofstream out(result_path);
    if (!out.is_open())
        return false;

    // map → vector
    std::vector<std::pair<std::string, double>> sorted_results(
        results.begin(), results.end());

    std::sort(sorted_results.begin(), sorted_results.end(),
              [](const auto &a, const auto &b)
              {
                  return a.second > b.second;
              });

    // output
    for (const auto &entry : sorted_results)
    {
        out << entry.first << "|" << entry.second << "\n";
    }

    out.close();
    return true;
}