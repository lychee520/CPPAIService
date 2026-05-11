#include"../include/AIUtil/AIFactory.h"  // 包含 StrategyFactory 类的头文件


/**
 * 获取策略工厂单例
 * @return 策略工厂实例
 */
StrategyFactory& StrategyFactory::instance() {
    static StrategyFactory factory;  // 静态局部变量，实现单例模式
    return factory;
}

/**
 * 注册策略
 * @param name 策略名称
 * @param creator 创建策略的函数
 */
void StrategyFactory::registerStrategy(const std::string& name, Creator creator) {
    creators[name] = std::move(creator);  // 移动语义，提高性能
}

/**
 * 创建策略
 * @param name 策略名称
 * @return 策略实例
 * @throws std::runtime_error 如果策略不存在
 */
std::shared_ptr<AIStrategy> StrategyFactory::create(const std::string& name) {
    auto it = creators.find(name);  // 查找策略
    if (it == creators.end()) {
        throw std::runtime_error("Unknown strategy: " + name);  // 策略不存在，抛出异常
    }
    return it->second();  // 调用创建函数
}
