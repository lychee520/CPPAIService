#pragma once
#include <string>          // 包含字符串处理头文件
#include <vector>          // 包含向量头文件
#include <utility>         // 包含 pair 头文件
#include <iostream>        // 包含输入输出流头文件
#include <sstream>         // 包含字符串流头文件
#include <memory>          // 包含智能指针头文件
#include <functional>      // 包含函数对象头文件
#include <unordered_map>   // 包含无序映射头文件


#include"AIStrategy.h"     // 包含策略接口头文件

/**
 * StrategyFactory 类
 * 策略工厂，用于创建和管理 AI 策略
 */
class StrategyFactory {

public:
    // 定义创建策略的函数类型
    using Creator = std::function<std::shared_ptr<AIStrategy>()>;

    /**
     * 获取策略工厂单例
     * @return 策略工厂实例
     */
    static StrategyFactory& instance();

    /**
     * 注册策略
     * @param name 策略名称
     * @param creator 创建策略的函数
     */
    void registerStrategy(const std::string& name, Creator creator);

    /**
     * 创建策略
     * @param name 策略名称
     * @return 策略实例
     */
    std::shared_ptr<AIStrategy> create(const std::string& name);

private:
    StrategyFactory() = default;  // 默认构造函数
    std::unordered_map<std::string, Creator> creators;  // 策略创建函数映射
};





/**
 * StrategyRegister 模板结构体
 * 用于自动注册策略
 * @tparam T 策略类型
 */
template<typename T>
struct StrategyRegister {
    /**
     * 构造函数，自动注册策略
     * @param name 策略名称
     */
    StrategyRegister(const std::string& name) {
        StrategyFactory::instance().registerStrategy(name, [] {
            std::shared_ptr<AIStrategy> instance = std::make_shared<T>();
            return instance;
            });
    }
};

