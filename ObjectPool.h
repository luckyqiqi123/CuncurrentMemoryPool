#pragma once
#include <iostream>
#include <mutex>
#include < stdlib.h >
#include < new>
#include <algorithm>
using namespace std;

template<class T>

class ObjectPool
{
public:
	T* New()
	{
		T* obj = nullptr;
	
		if (_freeList)
		{
			void* next = *((void**)_freeList);
			obj = (T*)_freeList;     //强转为同类型//
			_freeList = next;
		}
		else
		{
			if (_remainbite < sizeof(T))
			{
				_remainbite = 128 * 1024;
				_memory = (char*)malloc(128 * 1024);
				if (_memory == nullptr)
				{
					throw bad_alloc();
				}
			}
				//处理特殊情况
			//当obj小于标记内存的指针时，大小改为void*
				obj = (T*)_memory;
				size_t objSize = sizeof(T) < sizeof(void*) ? sizeof(void*) : sizeof(T);
				_remainbite -= objSize;
				_memory += objSize;
			new(obj)T;
			return obj;
		}
	}

		void Delete(T * obj)  //头删
		{
		
			obj->~T();
			*(void**)obj = _freeList;    //把obj存入专门储存内存的链表中，给freelist一个接口
			_freeList = (void*)obj;
		}
  private:
	char* _memory = nullptr; //指向大块内存的指针
	size_t _remainbite = 0;	//内存块剩余的字节数
	void* _freeList = nullptr;

	std::mutex _mtx;
};
//#pragma once
//#include <new>           // for std::bad_alloc
//#include <cstdlib>       // for malloc, free
//#include <mutex>
//#include <algorithm> // for std::max
//#include <iostream>
//using namespace std;
//
//template<class T>
//class ObjectPool
//{
//public:
//    ObjectPool() = default;
//    ~ObjectPool()
//    {
//        // 释放所有大块内存
//        for (auto* block : _blocks) {
//            free(block);
//        }
//    }
//
//    T* New()
//    {
//        T* obj = nullptr;
//        {
//            std::unique_lock<std::mutex> lock(_mtx);
//            if (_freeList) {
//                // 从空闲链表取
//                void* next = *static_cast<void**>(_freeList);
//                obj = static_cast<T*>(_freeList);
//                _freeList = next;
//            }
//            else {
//                // 需要新内存块
//                if (_remainBytes < sizeof(T)) {
//                    const size_t blockSize = 128 * 1024;
//                    char* newBlock = static_cast<char*>(malloc(blockSize));
//                    if (!newBlock) throw std::bad_alloc();
//                    _blocks.push_back(newBlock);
//                    _memory = newBlock;
//                    _remainBytes = blockSize;
//                }
//                // 分配一个对象空间
//                size_t objSize = std::max(sizeof(T), sizeof(void*));
//                obj = reinterpret_cast<T*>(_memory);
//                _memory += objSize;
//                _remainBytes -= objSize;
//            }
//        } // 锁释放，再构造对象
//
//        // 定位 new 构造
//        ::new (obj )T;  // 定位new，显示调用T的构造函数初始化
//        return obj;
//    }
//
//    void Delete(T* obj)
//    {
//        if (!obj) return;
//
//        obj->~T();
//
//        std::unique_lock<std::mutex> lock(_mtx);
//        // 头插回空闲链表
//        *reinterpret_cast<void**>(obj) = _freeList;
//        _freeList = obj;
//    }
//
//private:
//    char* _memory = nullptr;
//    size_t _remainBytes = 0;
//    void* _freeList = nullptr;
//    std::mutex _mtx;
//    std::vector<char*> _blocks;   // 记录所有分配的大块内存，用于析构时释放
//};


struct TreeNode
{
	int _val;
	TreeNode* _left;
	TreeNode* _right;

	TreeNode()
		:_val(0)
		, _left(nullptr)
		, _right(nullptr)
	{}
};

void TestObjectPool()
{
	// 申请释放的轮次
	const size_t Rounds = 5;

	// 每轮申请释放多少次
	const size_t N = 1000000;

	std::vector<TreeNode*> v1;
	v1.reserve(N);

	size_t begin1 = clock();
	for (size_t j = 0; j < Rounds; ++j)
	{
		for (int i = 0; i < N; ++i)
		{
			v1.push_back(new TreeNode);
		}
		for (int i = 0; i < N; ++i)
		{
			delete v1[i];
		}
		v1.clear();
	}

	size_t end1 = clock();

	std::vector<TreeNode*> v2;
	v2.reserve(N);

	ObjectPool<TreeNode> TNPool;
	size_t begin2 = clock();
	for (size_t j = 0; j < Rounds; ++j)
	{
		for (int i = 0; i < N; ++i)
		{
			v2.push_back(TNPool.New());
		}
		for (int i = 0; i < N; ++i)
		{
			TNPool.Delete(v2[i]);
		}
		v2.clear();
	}
	size_t end2 = clock();

	cout << "new cost time:" << end1 - begin1 << endl;
	cout << "object pool cost time:" << end2 - begin2 << endl;
}