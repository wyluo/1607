#include <stdio.h>
#include <algorithm>
#include <vector>
#define _GLIBCXX_PERMIT_BACKWARD_HASH
#include <hash_set>
#include <map>
#include <ext/hash_map>
#include <string.h>
#include <mutex>
#include <thread>
#include <chrono>
#include <bitset>
#include <pthread.h>
#include <functional>
#include <deque>
#include <list>
#include <queue>
#include <atomic>
#include <condition_variable>
#include <regex>
#include <unistd.h>
//#include <future>
#include <numeric>
#include <iterator>
#include <array>
#include <cfenv>
#include <cmath>
#include <ctime>
#include <random>
#define NUM_THREADS 5
#include "hal_trace.h"
#include "aiot_generic.h"

//Setting this parameter represents the state value that can access floating-point operation exceptions
using namespace std;
// using namespace this_thread;
using namespace __gnu_cxx;

////////////////////////static and dynamic muti stations/////////////////

int Add(int left, int right)
{
    return left + right;
}

double Add(double left, int right)
{
    return left + right;
}

class TakeBus
{
    public:
        void TakeBusToSubway()
        {
            TRACE(0,"go to Subway--->please take bus of 318");
        }
        void TakeBusToStation()
        {
            TRACE(0,"go to Station--->pelase Take Bus of 306 or 915");
        }
};
    //知道了去哪要做什么车可不行，我们还得知道有没有这个车
class Bus
{
    public:
        Bus(){};
        virtual void TakeBusToSomewhere(TakeBus& tb) = 0;
        virtual ~Bus(){};
};

class Subway:public Bus
{
    public:
        void TakeBusToSomewhere(TakeBus& tb)
        {
            tb.TakeBusToSubway();
        }
};

class Station :public Bus
{
    public:
    virtual void TakeBusToSomewhere(TakeBus& tb)
    {
        tb.TakeBusToStation();
    }
};

void static_dynamic_muti_station(void)
{
    TRACE(0,"%s..................start",__FUNCTION__);
    /////////////////static/////////////////
    int a;
    double b;
    a=Add(10, 20);
    TRACE(0,"a=%d",a);
    //Add(10.0, 20.0);  //这是一个问题代码
    b=Add(10.5,20);  //正常代码
    TRACE(0,"b=%f",b);//本平台暂不支持浮点型
    /////////////////////dynamic/////////////////////

    TakeBus tb;
    Bus* bu = NULL;
    Bus* bu2 = NULL;

    //假设有十辆公交车，如果是奇数就是去地铁口的，反之就是去火车站的
    for (int i = 1; i <= 15; ++i)
    {
        if ((rand() % i) & 1)
            bu = new Subway;
        else
            bu = new Station;
    }
    bu->TakeBusToSomewhere(tb);
    for (int i = 1; i <= 10; ++i)
    {
        if ((rand() % i) & 1)
            bu2 = new Subway;
        else
            bu2 = new Station;
    }

    bu2->TakeBusToSomewhere(tb);
    delete bu;
    delete bu2;

    TRACE(0,"%s..................done",__FUNCTION__);
}

/////////////////////////////inherit////////////////////////
class A
{
public:
    static int x;
    int a;
public:
    A(int a)
    {
        this->a = a;
        x +=10 ;
        TRACE(0,"father class");
    }
};

int A::x = 50;

class B:public A
{
    int a;
public:
    B(int a,int b):A(a)
    {
        this->a = b;
        x += 10;
        TRACE(0,"son class");
    }
    void printF()
    {
        TRACE(0,"A::a = %d",A::a);
    }
};

void class_inherit(void)
{
    TRACE(0,"%s..................start",__FUNCTION__);
    B b(20,10);
    TRACE(0,"sizeof(b)=%d",sizeof(b));
    A a(10);
    TRACE(0,"sizeof(a)=%d",sizeof(a));
    TRACE(0,"A::x=%d",A::x);
    TRACE(0,"%s..................done",__FUNCTION__);
}

void regex_match_search(void)
{
    TRACE(0,"%s..................start",__FUNCTION__);
    string str = "Hello_2018";
    smatch result;
    regex pattern("(.{5})_(\\d{4})");	//匹配5个任意单字符 + 下划线 + 4个数字

    if (regex_match(str, result, pattern))
    {
        for (unsigned int i = 0; i < result.size(); ++i) {
            TRACE(0,"result[%d] = %s.........",i,result[i].str().c_str());
        }
    }

    //遍历结果
    for (unsigned int i = 0; i < result.size(); ++i) {
        TRACE(0,"result[%d] = %s.........",i,result[i].str().c_str());
    }

    str = "Hello 2018, Bye 2017";
    smatch result2;
    regex pattern2("\\d{4}");	//匹配四个数字

    //迭代器声明
    string::const_iterator iterStart = str.begin();
    string::const_iterator iterEnd = str.end();

    while (regex_search(iterStart, iterEnd, result2, pattern2))
    {
        TRACE(0,"%s",result2[0].str().c_str());
        iterStart = result2[0].second;	//更新搜索起始位置,搜索剩下的字符串
    }
    TRACE(0,"%s..................done",__FUNCTION__);
}

//////////////////////////////////chrono////////////////////////////
long fibonacci(unsigned n)
{
    if (n < 2) return n;
    return fibonacci(n-1) + fibonacci(n-2);
}

void chrono_test(void)
{
    TRACE(0,"%s.......................start",__FUNCTION__);
    TRACE(0,"%s.......................start",__FUNCTION__);
    TRACE(0,"%s.......................start",__FUNCTION__);
    auto start = std::chrono::system_clock::now();
    TRACE(0,"...........................");
    printf("f(10) = %ld\n",fibonacci(10));
    TRACE(0,"#################################");
    auto end = std::chrono::system_clock::now();
    TRACE(0,"@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
    std::chrono::duration<double> elapsed_seconds = end-start;
    TRACE(0,"****************************************");
    std::time_t end_time = std::chrono::system_clock::to_time_t(end);
    TRACE(0,"$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$");
    TRACE(0,"finished computation at %s \n elapsed time: %lf s\n" ,std::ctime(&end_time),elapsed_seconds.count());
    TRACE(0,"%s.......................done ",__FUNCTION__);
    TRACE(0,"%s.......................done ",__FUNCTION__);
    TRACE(0,"%s.......................done ",__FUNCTION__);
}

#if 1
/////////////////////伪随机数生成//////////////////////////////
void frb_test(void)
{
    TRACE(0,"%s.........................start",__FUNCTION__);
    TRACE(0,"%s.........................start",__FUNCTION__);
    TRACE(0,"%s.........................start",__FUNCTION__);
    // 以随机值播种，若可能
    std::random_device r;

    // 选择 1 与 6 间的随机数
    std::default_random_engine e1(r());
    std::uniform_int_distribution<int> uniform_dist(1, 6);
    int mean = uniform_dist(e1);
    TRACE(0,"Randomly-chosen mean: %d",mean);

    // 生成围绕平均值的正态分布
    std::seed_seq seed2{r(), r(), r(), r(), r(), r(), r(), r()};
    std::mt19937 e2(seed2);
    std::normal_distribution<> normal_dist(mean, 2);

    std::map<int, int> hist;
    for (int n = 0; n < 10000; ++n) {
        ++hist[(int)std::round(normal_dist(e2))];
    }
    TRACE(0,"Normal distribution around ");
    for (auto p : hist) {
        //setprecision(1);控制输出流显示浮点数的数字个数。C++默认的流输出数值有效位是6
        //setw(2);在C++中，setw(int n)用来控制输出间隔。
        TRACE(0,"%d ",p.first);
    }
    TRACE(0,"%s.........................done",__FUNCTION__);
    TRACE(0,"%s.........................done",__FUNCTION__);
    TRACE(0,"%s.........................done",__FUNCTION__);
}
#endif

#if 0

///////////////////////////////////float environment////////////////////////////////
void printfRounding()
{
    printf ("now rounding using: ");
    switch (fegetround()) {
        case FE_DOWNWARD: printf ("downward"); break;
        case FE_TONEAREST: printf ("to-nearest"); break;
        case FE_TOWARDZERO: printf ("toward-zero"); break;
        case FE_UPWARD: printf ("upward"); break;
        default: printf ("unknown");
    }
    printf("\n");
}
void show_all_except(void)
{
    //设置该参数表示可以访问浮点运算异常的状态值
    #pragma STDC FENV_ACCESS ON
    //获取所有可能的异常
    int res = fetestexcept(FE_ALL_EXCEPT);

    printf( "Status: " );
    if(res & FE_INEXACT)//判断是否有精度损失的异常
    {
        printf( " inexact ");
    }
    if(res & FE_UNDERFLOW)//判断是否有下溢
    {
        printf( " underflow ");
    }
    if(res & FE_OVERFLOW)//判断是否有上溢
    {
        printf( " overflow ");
    }
    if(res & FE_DIVBYZERO)//判断是否有被0除
    {
        printf( " zero-divide ");
    }
    if(res & FE_INVALID)//判断是否有不合法的浮点运算
    {
        printf( " invalid ");
    }
    printf( " \n ");
}

void float_environment_test (void)
{
    fenv_t fe;
    printfRounding();//打印当前Rounding规则
    show_all_except();//打印当前异常状态
    fesetround(FE_TOWARDZERO);//设置Rounding规则为向0靠近
    feraiseexcept(FE_INEXACT);//注册一个精度丢失异常
    printfRounding();//重新打印当前Rounding规则
    show_all_except();//重新打印当前异常状态
    fegetenv(&fe);//获取当前浮点环境
    fesetenv(FE_DFL_ENV);//设置浮点环境为默认值
    printfRounding();//重新打印当前Rounding规则
    show_all_except();//重新打印当前异常状态
    fesetenv(&fe);//设置浮点环境为上次保存的浮点环境
    printfRounding();//重新打印当前Rounding规则
    show_all_except();//重新打印当前异常状态
    feraiseexcept(FE_OVERFLOW);//注册一个结果向上溢出异常
    feholdexcept(&fe);//保存当前浮点环境，并清除所有异常
    printfRounding();//重新打印当前Rounding规则
    show_all_except();//重新打印当前异常状态
    fesetenv(&fe);//设置浮点环境为上次保存的浮点环境
    printfRounding();//重新打印当前Rounding规则
    show_all_except();//重新打印当前异常状态
    return 0;
}

#endif


#if 0

///////////////////////////////float////////////////////////////////////
volatile double zero = 0.0; // 支持 FENV_ACCESS 处不需要 volatile
volatile double one = 1.0;  // 支持 FENV_ACCESS 处不需要 volatile

void float_test(void)
{
    feclearexcept(FE_ALL_EXCEPT);
    TRACE(0,"1.0/0.0 = %lf",1.0 / zero );
    if(fetestexcept(FE_DIVBYZERO)) {
        TRACE(0,"division by zero reported");
    } else {
        TRACE(0,"divsion by zero not reported\n");
    }

    feclearexcept(FE_ALL_EXCEPT);
    TRACE(0,"1.0/10 = %lf" ,one/10 );
    if(fetestexcept(FE_INEXACT)) {
        TRACE(0,"inexact result reported\n");
    } else {
        TRACE(0,"inexact result not reported\n");
    }

    feclearexcept(FE_ALL_EXCEPT);
    TRACE(0,"sqrt(-1) = %lf" , std::sqrt(-1));
    if(fetestexcept(FE_INVALID)) {
        TRACE(0,"invalid result reported\n");
    } else {
        TRACE(0,"invalid result not reported\n");
    }
    return 0;
}

#endif


#if 0
////////////////////////////////memory_order///////////////////////////////
std::atomic<int> cnt = {0};

void f()
{
    TRACE(0,"%s......................start",__FUNCTION__);
    TRACE(0,"%s......................start",__FUNCTION__);
    TRACE(0,"%s......................start",__FUNCTION__);
    for (int n = 0; n < 1000; ++n) {
        cnt.fetch_add(1, std::memory_order_relaxed);
    }
}

void memory_order_test(void)
{
    std::vector<std::thread> v;
    for (int n = 0; n < 10; ++n) {
        v.emplace_back(f);
    }
    for (auto& t : v) {
        t.join();
    }
    TRACE(0,"Final counter value is %d",cnt);
    TRACE(0,"%s......................done",__FUNCTION__);
    TRACE(0,"%s......................done",__FUNCTION__);
    TRACE(0,"%s......................done",__FUNCTION__);
    return 0;
}
#endif

//////////////////////////////////array///////////////////////////////////
void array_test(void)
{
    TRACE(0,"%s......................start",__FUNCTION__);
    TRACE(0,"%s......................start",__FUNCTION__);
    TRACE(0,"%s......................start",__FUNCTION__);
    // 用聚合初始化构造
    std::array<int, 3> a1{ {1, 2, 3} }; // CWG 1270 重申前的 C++11 中要求双花括号
                                        // （ C++11 之后的版本和 C++14 起不要求）
    // std::array<int, 3> a2 = {1, 2, 3};  // = 后决不要求
    std::array<std::string, 2> a3 = { std::string("a"), "b" };

    // 支持容器操作
    std::sort(a1.begin(), a1.end());
    printf("\n");
    // 支持带范围 for 循环

    for(const auto& s2: a3)
    {
        int len=a3.size()+1;
        char s[len] = {0};
        strncpy(s, s2.c_str(), len - 1);
        TRACE(0,"%s ... ",s);
    }

    TRACE(0,"%s......................done",__FUNCTION__);
    TRACE(0,"%s......................done",__FUNCTION__);
    TRACE(0,"%s......................done",__FUNCTION__);
}

///////////////////////////////map/////////////////////////
template<typename Map>
void print_map(Map& m)
{
   TRACE(0,"{");
   for(auto p: m)
        TRACE(0,"%s  :  %d ",p.first.c_str(), p.second);
}

struct Point { double x, y; };
struct PointCmp {
    bool operator()(const Point& lhs, const Point& rhs) const {
        return lhs.x < rhs.x; // NB 。有意忽略 y
    }
};

void map_test(void)
{
    TRACE(0,"%s ..................... start",__FUNCTION__);
    TRACE(0,"%s ..................... start",__FUNCTION__);
  // (1) 默认构造函数
  std::map<std::string, int> map1;
  map1["something"] = 69;
  map1["anything"] = 199;
  map1["that thing"] = 50;
  printf("map1 = ");
  print_map(map1);

  // (2) 范围构造函数
  std::map<std::string, int> iter(map1.find("anything"), map1.end());
  printf("\niter = ");
  print_map(iter);
  printf( "map1 = ");
  print_map(map1);

  // (3) 复制构造函数
  std::map<std::string, int> copied(map1);
  printf("\ncopied = ");
  print_map(copied);
  printf("map1 = ");
  print_map(map1);

  // (4) 移动构造函数
  std::map<std::string, int> moved(std::move(map1));
  printf("\nmoved = ");
  print_map(moved);
  printf( "map1 = ");
  print_map(map1);

  // (5) initializer_list 构造函数
  const std::map<std::string, int> init {
    {"this", 100},
    {"can", 100},
    {"be", 100},
    {"const", 100},
  };
  printf("\ninit = ");
  print_map(init);

  // 定制关键类选项 1 ：
  // 使用比较 struct
  std::map<Point, double, PointCmp> mag = {
      { {5, -12}, 13 },
      { {3, 4},   5 },
      { {-8, -15}, 17 }
  };

  for(auto p : mag)
      TRACE(0,"The magnitude of ( %lf , %lf ) is %lf )",p.first.x , p.first.y , p.second );

  // 定制关键类选项 2 ：
  // 使用比较 lambda
  // 此 lambda 按照其模比较点，注意其中模取自局部变量 mag
  auto cmpLambda = [&mag](const Point &lhs, const Point &rhs) { return mag[lhs] < mag[rhs]; };
  // 你亦可使用不依赖局部变量的 lambda ，像这样：
  // auto cmpLambda = [](const Point &lhs, const Point &rhs) { return lhs.y < rhs.y; };
  std::map<Point, double, decltype(cmpLambda)> magy(cmpLambda);

  // 各种插入元素的方式：
  magy.insert(std::pair<Point, double>({5, -12}, 13));
  magy.insert({ {3, 4}, 5});
  magy.insert({Point{-8.0, -15.0}, 17});

  printf("\n");
  for(auto p : magy)
      TRACE(0,"The magnitude of ( %lf , %lf ) is %lf )",p.first.x , p.first.y , p.second );

  TRACE(0,"%s ..................... done",__FUNCTION__);
  TRACE(0,"%s ..................... done",__FUNCTION__);
  TRACE(0,"%s ..................... done",__FUNCTION__);
}

////////////////////////duration////////////////////////////////
constexpr auto year = 3155; // 格里高利历年的平均秒数
void duration_test(void)
{
    TRACE(0,"%s...........................start",__FUNCTION__);
    using shakes = std::chrono::duration<int, std::ratio<1, 10000>>;
    using jiffies = std::chrono::duration<int, std::centi>;
    using microfortnights = std::chrono::duration<float, std::ratio<14*24*6*6, 100>>;
    using nanocenturies = std::chrono::duration<float, std::ratio<100*year, 10>>;

    std::chrono::seconds sec(1);

    printf("1 second is:\n");

    // 无精度损失的整数尺度转换：无转型
    /*
    std::cout << std::chrono::microseconds(sec).count() << " microseconds\n"
              << shakes(sec).count() << " shakes\n"
              << jiffies(sec).count() << " jiffies\n";
    */
    printf("%lld,microseconds\n ",std::chrono::microseconds(sec).count());
    printf("%d,shakes\n",shakes(sec).count());
    printf(" %d,jiffies\n",jiffies(sec).count());
    // 有精度损失的整数尺度转换：需要转型
    printf( "%lld minutes\n",std::chrono::duration_cast<std::chrono::minutes>(sec).count());

    // 浮点尺度转换：无转型
    /*
    std::cout << microfortnights(sec).count() << " microfortnights\n"
              << nanocenturies(sec).count() << " nanocenturies\n";
              */
    printf("%f microfortnights\n",static_cast<double>(microfortnights(sec).count()));
    printf("%f nanocenturies\n",static_cast<double>(nanocenturies(sec).count()));
    TRACE(0,"%s...........................done",__FUNCTION__);
}

#if 0
///////////////////////promise////////////////////////////
void accumulate(std::vector<int>::iterator first,
                std::vector<int>::iterator last,
                std::promise<int> accumulate_promise)
{
    int sum = std::accumulate(first, last, 0);
    accumulate_promise.set_value(sum);  // 提醒 future
}

void do_work(std::promise<void> barrier)
{
    std::this_thread::sleep_for(std::chrono::seconds(1));
    barrier.set_value();
}

void promise_test(void)
{
    TRACE(0,"%s......................start",__FUNCTION__);
    // 演示用 promise<int> 在线程间传递结果。
    std::vector<int> numbers = { 1, 2, 3, 4, 5, 6 };
    std::promise<int> accumulate_promise;
    std::future<int> accumulate_future = accumulate_promise.get_future();
    std::thread work_thread(accumulate, numbers.begin(), numbers.end(),
                            std::move(accumulate_promise));
    accumulate_future.wait();  // 等待结果
    int num = accumulate_future.get();
    TRACE(0,"result= %d",num);
    work_thread.join();  // wait for thread completion

    // 演示用 promise<void> 在线程间对状态发信号
    std::promise<void> barrier;
    std::future<void> barrier_future = barrier.get_future();
    std::thread new_work_thread(do_work, std::move(barrier));
    barrier_future.wait();
    new_work_thread.join();
    TRACE(0,"%s......................done",__FUNCTION__);
    return 0;
}
////////////////////////future//////////////////////////
int future_test()
{
    TRACE(0,"%s............................start",__FUNCTION__);
    TRACE(0,"%s............................start",__FUNCTION__);
    TRACE(0,"%s............................start",__FUNCTION__);

    // 来自 packaged_task 的 future
    std::packaged_task<int()> task([](){ return 7; }); // 包装函数
    std::future<int> f1 = task.get_future();  // 获取 future
    std::thread(std::move(task)).detach(); // 在线程上运行

    // 来自 async() 的 future
    std::future<int> f2 = std::async(std::launch::async, [](){ return 8; });

    // 来自 promise 的 future
    std::promise<int> p;
    std::future<int> f3 = p.get_future();
    std::thread( [&p]{ p.set_value_at_thread_exit(9); }).detach();

    //printf_raw("Waiting.....%s" ,std::flush);
    f1.wait();
    f2.wait();
    f3.wait();
    TRACE(0,"Done!\nResults are: %d , %d , %d ",f1.get() , f2.get() , f3.get());
    TRACE(0,"%s............................done",__FUNCTION__);
    TRACE(0,"%s............................done",__FUNCTION__);
    TRACE(0,"%s............................done",__FUNCTION__);
    return 0;
}
#endif

//////////////////////////regex(Regular Expression)/////////////////////////////////////////////
void regex_test(void)
{
    string s = "Some people, when confronted with a problem, think "
        "\"I know, I'll use regular expressions.\" "
        "Now they have two problems.";

    regex self_regex("REGULAR EXPRESSIONS",
            regex_constants::ECMAScript | regex_constants::icase);
    if (regex_search(s, self_regex)) {
        TRACE(0,"Text contains the phrase 'regular expressions'");
    }

    regex word_regex("(\\S+)");
    auto words_begin =
        sregex_iterator(s.begin(), s.end(), word_regex);
    auto words_end = sregex_iterator();

   TRACE(0,"Found %d words",distance(words_begin, words_end));

    const int N = 6;
    TRACE(0,"Words longer than 6 characters");
    for (sregex_iterator i = words_begin; i != words_end; ++i) {
        smatch match = *i;
        string match_str = match.str();
        if (match_str.size() > N) {
            int len=match_str.length()+1;
            char s[len] = " ";
            strncpy(s,match_str.c_str(),len);
            TRACE(0," %s",s);
        }
    }

    regex long_word_regex("(\\w{7,})");
    string new_s = regex_replace(s, long_word_regex, "[$&]");
    int len2=new_s.length()+1;
    char s2[len2] = " ";
    strncpy(s2,new_s.c_str(),len2);
    TRACE(0,"%s  ",s2);
}
#if 0
///////////////////////////////////////////////yield_test////////////////////////////////////////////
void little_sleep(std::chrono::microseconds us)
{
    TRACE(0,"-------------------------------------------");
    auto start = std::chrono::high_resolution_clock::now();
    TRACE(0,"-------------------------------------------");
    auto end = start + us;
    //TRACE(0,"start= %d ,us = %d , end = %ld ",start,us,end);
    TRACE(0,"-------------------------------------------");
    do {
        std::this_thread::yield();
        TRACE(0,"----------------------------------do---------");
    } while (std::chrono::high_resolution_clock::now() > end);
    TRACE(0,"..................thread.....................");
}

void yield_test(void)
{
    TRACE(0,"%s..................start",__FUNCTION__);
    auto start = std::chrono::high_resolution_clock::now();

    TRACE(0,"##################################################");
    little_sleep(std::chrono::microseconds(100));
    sleep(5);
    TRACE(0,"##################################################");
    auto elapsed = std::chrono::high_resolution_clock::now() - start;
    TRACE(0,"##################################################");
    TRACE(0,"waited for %ld microseconds\n",std::chrono::duration_cast<std::chrono::microseconds>(elapsed));

    TRACE(0,"%s................................done",__FUNCTION__);
}


/////////////////////////////get_id_test//////////////////////////////
std::mutex g_display_mutex;

void foo()
{
    std::thread::id this_id = std::this_thread::get_id();

    g_display_mutex.lock();
    printf( "thread 0x%x sleeping...\n", this_id);
    g_display_mutex.unlock();

    std::this_thread::sleep_for(std::chrono::seconds(1));
}

void get_id_test(void)
{
    TRACE(0,"%s......................start",__FUNCTION__);
    TRACE(0,"%s......................start",__FUNCTION__);
    TRACE(0,"%s......................start",__FUNCTION__);

    std::thread t1(foo);
    std::thread t2(foo);

    t1.join();
    t2.join();

    TRACE(0,"%s......................done",__FUNCTION__);
    TRACE(0,"%s......................done",__FUNCTION__);
    TRACE(0,"%s......................done",__FUNCTION__);
}

/////////////////////////////////////condition_variable/////////////////////////////////
std::mutex m;
extern std::condition_variable cv;
std::string data;
bool ready = false;
bool processed = false;

void worker_thread()
{
    // 等待直至 main() 发送数据
    std::unique_lock<std::mutex> lk(m);
    cv.wait(lk, []{return ready;});

    // 等待后，我们占有锁。
    TRACE(0,"Worker thread is processing dataS");
    data += " after processing";

    // 发送数据回 main()
    processed = true;
    TRACE(0,"Worker thread signals data processing completed");

    // 通知前完成手动解锁，以避免等待线程才被唤醒就阻塞（细节见 notify_one ）
    lk.unlock();
    cv.notify_one();
}

void condition_variable_test(void)
{
    TRACE(0,"%s.....................start",__FUNCTION__);
    std::thread worker(worker_thread);

    data = "Example data";
    // 发送数据到 worker 线程
    {
        std::lock_guard<std::mutex> lk(m);
        ready = true;
        TRACE(0,"main() signals data ready for processing");
    }
    cv.notify_one();

    // 等候 worker
    {
        std::unique_lock<std::mutex> lk(m);
        cv.wait(lk, []{return processed;});
    }
    int len=data.length()+1;
    char data2[len]= " ";
    strncpy(data2,data.c_str(),data.length()+1);
    TRACE(0,"Back in main(), data = %s" ,data2);
    worker.join();

    TRACE(0,"%s.....................done",__FUNCTION__);
    return 0;
}

////////////////////////lock//////////////////////////
struct Employee {
    Employee(std::string id) : id(id) {}
    std::string id;
    std::vector<std::string> lunch_partners;
    std::mutex m;
    std::string output() const
    {
        std::string ret = "Employee " + id + " has lunch partners: ";
        for( const auto& partner : lunch_partners )
            ret += partner + " ";
        return ret;
    }
};

void send_mail(Employee &, Employee &)
{
    std::this_thread::sleep_for(std::chrono::seconds(1));
}

void assign_lunch_partner(Employee &e1, Employee &e2)
{
    static std::mutex io_mutex;
    {
        std::lock_guard<std::mutex> lk(io_mutex);
        TRACE(0,"%s", e1.id," and %s",e2.id ," are waiting for locks" );
    }
    {
        std::lock(e1.m, e2.m);
        std::lock_guard<std::mutex> lk1(e1.m, std::adopt_lock);
        std::lock_guard<std::mutex> lk2(e2.m, std::adopt_lock);
        {
            std::lock_guard<std::mutex> lk(io_mutex);
            TRACE(0,"%s and %s  got locks", e1.id,e2.id );
        }
        e1.lunch_partners.push_back(e2.id);
        e2.lunch_partners.push_back(e1.id);
    }

    send_mail(e1, e2);
    send_mail(e2, e1);
}

/////////////////////////////lock////////////////////////////
void lock_test(void)
{
    TRACE(0,"%s ....................start",__FUNCTION__);
    TRACE(0,"%s ....................start",__FUNCTION__);
    TRACE(0,"%s ....................start",__FUNCTION__);

    Employee alice("alice"), bob("bob"), christina("christina"), dave("dave"); 
    std::vector<std::thread> threads;
    threads.emplace_back(assign_lunch_partner, std::ref(alice), std::ref(bob));
    threads.emplace_back(assign_lunch_partner, std::ref(christina), std::ref(bob));
    threads.emplace_back(assign_lunch_partner, std::ref(christina), std::ref(alice));
    threads.emplace_back(assign_lunch_partner, std::ref(dave), std::ref(bob));

    for (auto &thread : threads) thread.join();
    TRACE(0,"lock_test output");

    TRACE(0,"%s \n",alice.output());
    TRACE(0,"%s \n",bob.output());
    TRACE(0,"%s \n",christina.output());
    TRACE(0,"%s \n",dave.output());

    //printf("%s %s %s %s\n",alice.output(),bob.output(),christina.output(),dave.output());

    TRACE(0,"%s ....................done",__FUNCTION__);
    TRACE(0,"%s ....................done",__FUNCTION__);
    TRACE(0,"%s ....................done",__FUNCTION__);
}

///////////////////////////mutex///////////////////////////
map<string, string > g_pages2;
mutex g_pages_mutex2;

void save_page(const string url)
{
    //this_thread::sleep_for(chrono::seconds(2));
    char result[] = {"fake content"};
    char url2[]={" "};
    strncpy(url2, url.c_str(), url.length() + 1);

    lock_guard<mutex> guard(g_pages_mutex2);
    g_pages2[url2] = result;
}

void mutex_test(void)
{
    TRACE(0,"%s..................start",__FUNCTION__);
    TRACE(0,"%s..................start",__FUNCTION__);
    TRACE(0,"%s..................start",__FUNCTION__);
    string s1 = "http://foo";
    string s2 = "http://bar";

    thread t1(save_page, s1);
    thread t2(save_page, s2);
    t1.join();
    t2.join();
    //it is safe to visit g_pages2,because the life time of t1/t2 is over
    sleep_for(chrono::seconds(3));
    for (const auto &pair : g_pages2) {
        char first[]={" "};
        char second[]={" "};
        strncpy(first, pair.first.c_str(), pair.first.length() + 1);
        strncpy(second, pair.second.c_str(), pair.second.length() + 1);
        TRACE(0,"%s => %s",first , second);
    }
    TRACE(0,"%s..................done",__FUNCTION__);
    TRACE(0,"%s..................done",__FUNCTION__);
    TRACE(0,"%s..................done",__FUNCTION__);
}

///////////////////////atomic/////////////////////////////
atomic<bool> start (false);//the original of this words is atomic<bool> start = false;fail : use of deleted function 'atomic<short int>::atomic(const atomic<short int>&)'
atomic_flag win;

void runPlayers(int id)
{
    while (!start)
    {
        yield();
    }

    for (int i = 0; i < 10000; ++i);

    if (!win.test_and_set())
    {
        TRACE(0,"Thread #%d won", id );
    }
}

void atomic_test(void)
{
    TRACE(0,"%s ........................ start",__FUNCTION__);
    TRACE(0,"%s ........................ start",__FUNCTION__);
    TRACE(0,"%s ........................ start",__FUNCTION__);

    vector<thread> runner;
    for (int i = 1; i <= 10; ++i)
    {
        runner.push_back(thread(runPlayers, i));
    }
    sleep_for(chrono::seconds(3));
    start = true;
    for (const auto &t : runner)
        t.join();

    TRACE(0,"%s ........................ done",__FUNCTION__);
    TRACE(0,"%s ........................ done",__FUNCTION__);
    TRACE(0,"%s ........................ done",__FUNCTION__);
}
#endif

///////////////////////////////////priority_queue///////////////////////////////
template<typename T>
void print_queue(T& q) {
    while(!q.empty()) {
        TRACE(0,"%d ",q.top());
        q.pop();
    }
    printf("\n");
}

void priority_queue_test(void) {
    TRACE(0,"%s...............start",__FUNCTION__);
    TRACE(0,"%s...............start",__FUNCTION__);
    TRACE(0,"%s...............start",__FUNCTION__);

    priority_queue<int> q;

    for(int n : {1,8,5,6,3,4,0,9,7,2})
        q.push(n);

    print_queue(q);

    priority_queue<int, vector<int>, greater<int> > q2;

    for(int n : {1,8,5,6,3,4,0,9,7,2})
        q2.push(n);

    print_queue(q2);

    auto cmp = [](int left, int right) { return (left ^ 1) < (right ^ 1);};
    priority_queue<int, vector<int>, decltype(cmp)> q3(cmp);

    for(int n : {1,8,5,6,3,4,0,9,7,2})
        q3.push(n);

    print_queue(q3);

    TRACE(0,"%s...............done",__FUNCTION__);
    TRACE(0,"%s...............done",__FUNCTION__);
    TRACE(0,"%s...............done",__FUNCTION__);
}

///////////////////////////////////list//////////////////////////////
void list_test(void)
{
    TRACE(0,"%s .................  start",__FUNCTION__);
    TRACE(0,"%s .................  start",__FUNCTION__);
    TRACE(0,"%s .................  start",__FUNCTION__);
    list<int> l = { 7, 5, 16, 8 };
    l.push_front(25);
    l.push_back(13);
    auto it = find(l.begin(), l.end(), 16);
    if (it != l.end()) {
        l.insert(it, 42);
    }
    for (int n : l) {
        TRACE(0,"%d  ", n );
    }
    TRACE(0,"%s .................  done",__FUNCTION__);
    TRACE(0,"%s .................  done",__FUNCTION__);
    TRACE(0,"%s .................  done",__FUNCTION__);
}

//////////////////////deque////////////////////////
void deque_test(void)
{
    TRACE(0,"%s..............start",__FUNCTION__);
    TRACE(0,"%s..............start",__FUNCTION__);
    TRACE(0,"%s..............start",__FUNCTION__);
    deque<int> d = {7, 5, 16, 8};
    d.push_front(13);
    d.push_back(25);
    for(int n : d) {
        TRACE(0,"%d  ",n);
    }
    TRACE(0,"%s..............done",__FUNCTION__);
    TRACE(0,"%s..............done",__FUNCTION__);
    TRACE(0,"%s..............done",__FUNCTION__);
}

#if 0
/////////////////////////try_lock///////////////////////
void try_lock_test(void)
{
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    int foo_count = 0;
    mutex foo_count_mutex;
    int bar_count = 0;
    mutex bar_count_mutex;
    int overall_count = 0;
    bool done = false;
    mutex done_mutex;

    auto increment = [](int &counter, mutex &m,  const char *desc) {
        for (int i = 0; i < 10; ++i) {
            unique_lock<mutex> lock(m);
            ++counter;
            printf(" %s :  %d\n",desc ,counter);
            lock.unlock();
            this_thread::sleep_for(chrono::seconds(1));
        }
    };

    thread increment_foo(increment, ref(foo_count),
        ref(foo_count_mutex), "foo");
    thread increment_bar(increment, ref(bar_count),
        ref(bar_count_mutex), "bar");

    thread update_overall([&]() {
        done_mutex.lock();
        while (!done) {
            done_mutex.unlock();
            int result = try_lock(foo_count_mutex, bar_count_mutex);
            if (result == -1) {
                overall_count += foo_count + bar_count;
                foo_count = 0;
                bar_count = 0;
                printf("overall: %d\n",overall_count);
                foo_count_mutex.unlock();
                bar_count_mutex.unlock();
            }
            this_thread::sleep_for(chrono::seconds(2));
            done_mutex.lock();
        }
        done_mutex.unlock();
    });

    increment_foo.join();
    increment_bar.join();
    done_mutex.lock();
    done = true;
    done_mutex.unlock();
    update_overall.join();

    TRACE(0,"Done processing \n foo: %d\n bar: %d\n overall: %d\n",foo_count,bar_count,overall_count);
    TRACE(0,"%s.............................done",__FUNCTION__);
    TRACE(0,"%s.............................done",__FUNCTION__);
    TRACE(0,"%s.............................done",__FUNCTION__);
}

//////////////////////////////////pthread////////////////////////////
//the function of thread
void* say_hello(void* args)
{
    TRACE(0,"Hello Runoob !" );
}

void pthread_test(void)
{
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    //indentify the id variable of thread, multi-variable use array
    pthread_t tids[NUM_THREADS];
    for(int i = 0; i < NUM_THREADS; ++i)
    {
        //parameters:the id of thread,the parameter of thread , the  callback function ,the parameter of callback function
        int ret = pthread_create(&tids[i], NULL, say_hello, NULL);

        if (ret != 0)
        {
           TRACE(0,"pthread_create error: error_code= %d" , ret );
        }
    }

    TRACE(0,"%s................done",__FUNCTION__);
    TRACE(0,"%s................done",__FUNCTION__);
    TRACE(0,"%s................done",__FUNCTION__);
}
#endif
////////////////////////////////////bitset/////////////////////////////////
void print(bitset<16>& b){
    int i=0;
    int bsize=b.size();
    for(i=0;i<bsize;++i)
        TRACE(0,"%d",int(b[i]));
    TRACE(0,"\n");
}

void bitset_test(void)
{
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);

    string str="001111111111110000";
    bitset<16> b1;
    bitset<16> b2(25);
    bitset<16> b3(str,2,15);
    print(b1);print(b2);print(b3);
    int c1=b2.count();
    TRACE(0,"b2.count: %d",c1);
    bool l1=b1.any();
    bool l2=b2.any();
    TRACE(0,"b1.any(): %d ,b2.any(): %d",(int)l1,(int)l2);
    bool n1=b1.none();
    bool n2=b2.none();
    TRACE(0,"b1.none(): %d ,b2.none(): %d",(int)n1,(int)n2);
    bool t1=b2.test(0);
    bool t2=b2.test(1);
    TRACE(0,"b1.test(): %d ,b2.test(): %d",(int)t1,(int)t2);
    b1.set(5,1);
    print(b1);
    b1.reset(5);
    print(b1);
    b1.flip();
    print(b1);
    unsigned long ull=b1.to_ulong();
    TRACE(0,"b1 %lu",(unsigned long)ull);
    string s=b1.to_string();
    int len=s.length()+1;
    char s1[len]=" ";
    strncpy(s1,s.c_str(),s.length()+1);
    TRACE(0,"b1:%s",s1);
    print(b1);
    TRACE(0,"%s ....................done",__FUNCTION__);
    TRACE(0,"%s ....................done",__FUNCTION__);
    TRACE(0,"%s ....................done",__FUNCTION__);
}

#if 0
//////////////////////////////unique_lock_test///////////////////////
struct Box {
    explicit Box(int num) : num_things{num} {}

    int num_things;
    mutex m;
};

void transfer(Box &from, Box &to, int num)
{
    unique_lock<mutex> lock1(from.m, defer_lock);
    unique_lock<mutex> lock2(to.m, defer_lock);
    lock(lock1, lock2);

    from.num_things -= num;
    to.num_things += num;
}

void unique_lock_test(void)
{
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    Box acc1(100);
    Box acc2(50);

    thread t1(transfer, ref(acc1), ref(acc2), 10);
    thread t2(transfer, ref(acc2), ref(acc1), 5);

    t1.join();
    t2.join();

    TRACE(0,"%s ....................done",__FUNCTION__);
    TRACE(0,"%s ....................done",__FUNCTION__);
    TRACE(0,"%s ....................done",__FUNCTION__);
}
#endif

////////////////////////////////algorithm/////////////////////////
void print(int v)
{
    TRACE(0,"%d ",v);
}

void algorithm_test(void)
{
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    TRACE(0,".................%s  start",__FUNCTION__);
    // s
    vector<int> v1,v2,v3;
    for (int i=0;i<10;i++)
    {
        v1.push_back(i);
        v2.push_back(i+5);
    }
    v3.resize(10);
    set_intersection(v1.begin(),v1.end(),v2.begin(),v2.end(),v3.begin());
    //for_each(v3.begin(),v3.end(),print);
    TRACE(0,".................%s  done",__FUNCTION__);
    TRACE(0,".................%s  done",__FUNCTION__);
    TRACE(0,".................%s  done",__FUNCTION__);
}

///////////////////////////string////////////////////////////
void string_test(void)
{
    char s[]=" We will be the best one!";
    TRACE(0,"%s ......................",s);
    char buf[]="hello@boy@this@is@Bes!";
    char *temp=strtok(buf,"@");
    while(temp)
    {
        TRACE(0,"%s ",temp);
        temp=strtok(NULL,"@");
    }
    TRACE(0,"\n");
    TRACE(0,"%s..............done",__FUNCTION__);
    TRACE(0,"%s..............done",__FUNCTION__);
    TRACE(0,"%s..............done",__FUNCTION__);
}

/////////////////////////////hashMap////////////////////////////
struct hash_key_t
{
    hash_key_t(int _id, int _val) : id(_id), val(_val){}
    int id = 0;
    int val = 0;

    // hash_map
    bool operator ==(const hash_key_t& p) const
    {
        return (id == p.id) && (val == p.val);
    }
};

struct hash_func_t
{
    size_t operator()(const hash_key_t& p1) const
    {
        size_t key = ~p1.id + (p1.id << 15); // key = (key << 15) - key - 1;
        key = key ^ (key >> 12);
        key = key + (key << 2);
        key = key ^ (key >> 4);
        key = key * 2057; // key = (key + (key << 3)) + (key << 11);
        key = key ^ (key >> 16);
        return key;
    }
};

void TestHashMap(void)
{
    TRACE(0,"---- TestHashMap com_hash_map ---\n");
    hash_map<int, string> com_hash_map;
    com_hash_map.insert(make_pair(100, "Hello"));
    com_hash_map.insert(make_pair(101, "World"));

    TRACE(0,"---- TestHashMap def_hash_map ---\n");
    hash_map<hash_key_t, string, hash_func_t> def_hash_map;
    hash_key_t k1(1, 100), k2(2, 200);
    def_hash_map.insert(make_pair(k1, "Fine"));
    def_hash_map.insert(make_pair(k2, "Tks"));
}

struct map_key_t
{
    map_key_t(int _id, int _val) : id(_id), val(_val){}
    int id = 0;
    int val = 0;
 
    // map
    bool operator <(const map_key_t& p) const
    {
        return (id < p.id) || (id == p.id && val < p.val);
    }
};

void TestMap(void)
{
    TRACE(0,"---- TestMap --- com_map \n");
    map<int, string> com_map;
    com_map.insert(make_pair(100, "Leon"));
    com_map.insert(make_pair(101, "Lucifer"));

    TRACE (0,"---- TestMap --- key_map \n");
    map_key_t k1(1, 100), k2(1, 110),k3(10, 99);
    map<map_key_t, string> key_map;
    key_map.insert(make_pair(k1, "Leon"));
    key_map.insert(make_pair(k2, "Lucifer"));
    key_map.insert(make_pair(k3, "Lucy"));
}

void hashmap_test(void)
{
    TRACE(0,"..............%s start",__FUNCTION__);
    TRACE(0,"..............%s start",__FUNCTION__);
    TRACE(0,"..............%s start",__FUNCTION__);

    TestHashMap();
    TestMap();

    TRACE(0,"..............%s done",__FUNCTION__);
    TRACE(0,"..............%s done",__FUNCTION__);
    TRACE(0,"..............%s done",__FUNCTION__);
}

/////////////////////////hash_set//////////////////////////
void hash_set_main(void)
{
    TRACE(0,"%s.......start",__FUNCTION__);
    TRACE(0,"%s.......start",__FUNCTION__);
    TRACE(0,"%s.......start",__FUNCTION__);
    const int N= 3;
    int s1[N]={1,2,3};
    int s2[N]={4,5,6};
    hash_set<int> sa(s1,s1+N);
    hash_set<int> sb(s2,s2+N);
    hash_set<int> sc;
    int num;
    num=sa.size();
    TRACE(0,"%s's num is %d........",__FUNCTION__,num);
    TRACE(0,"%s.......done",__FUNCTION__);
    TRACE(0,"%s.......done",__FUNCTION__);
    TRACE(0,"%s.......done",__FUNCTION__);
}

/////////////////////////////////vecotr/////////////////////////////////////
typedef struct rect
{
    int id;
    int length;
    int width;
}Rect;

void vector_main(void)
{
    TRACE(0,"%s.................start",__FUNCTION__);
    TRACE(0,"%s.................start",__FUNCTION__);
    TRACE(0,"%s.................start",__FUNCTION__);
    vector<Rect> vec;
    Rect rect;
    rect.id=1;
    rect.length=2;
    rect.width=3;
    vec.push_back(rect);
    TRACE(0,"%s...................done",__FUNCTION__);
    TRACE(0,"%s....................done",__FUNCTION__);
    TRACE(0,"%s.....................done",__FUNCTION__);
}

APP_FEATURE_INIT(vector_main);
APP_FEATURE_INIT(hashmap_test);
APP_FEATURE_INIT(TestMap);
APP_FEATURE_INIT(TestHashMap);
APP_FEATURE_INIT(string_test);
APP_FEATURE_INIT(algorithm_test);
// APP_FEATURE_INIT(unique_lock_test);
APP_FEATURE_INIT(bitset_test);
// APP_FEATURE_INIT(pthread_test);
// APP_FEATURE_INIT(try_lock_test);
APP_FEATURE_INIT(deque_test);
APP_FEATURE_INIT(list_test);
APP_FEATURE_INIT(priority_queue_test);
// APP_FEATURE_INIT(atomic_test);
// APP_FEATURE_INIT(mutex_test);
// APP_FEATURE_INIT(lock_test);
// APP_FEATURE_INIT(condition_variable_test);
// APP_FEATURE_INIT(get_id_test);
// APP_FEATURE_INIT(yield_test);
APP_FEATURE_INIT(regex_test);
// APP_FEATURE_INIT(promise_test);
APP_FEATURE_INIT(duration_test);
APP_FEATURE_INIT(map_test);
APP_FEATURE_INIT(array_test);
APP_FEATURE_INIT(frb_test);
APP_FEATURE_INIT(chrono_test);
APP_FEATURE_INIT(regex_match_search);
APP_FEATURE_INIT(class_inherit);
APP_FEATURE_INIT(static_dynamic_muti_station);

