// Copyright (c) 2017, Tencent Inc.
// All rights reserved.
//
// Description: 单测公共辅助 —— 创建桶（容忍删除后的保留期）
//
// 桶被删除后有一段保留期（实测最长约 2 分钟），期间用同一个名字重建会返回
// 409 BucketDeleteReserved("This bucket is reserved and its resources are
// being cleaned up.")。以下场景都会触发：
//   - 同一次运行内删桶后立即重建
//   - 上一轮运行末尾（如 TearDownTestCase）删桶，下一轮运行开头重建
// 遇到该错误时等待后重试，其他结果直接返回。

#ifndef QCLOUD_COS_UNITTEST_BUCKET_CREATE_HELPER_H_
#define QCLOUD_COS_UNITTEST_BUCKET_CREATE_HELPER_H_

#include <chrono>
#include <iostream>
#include <thread>

#include "cos_api.h"

namespace qcloud_cos {
namespace ut_helper {

inline CosResult PutBucketWithRetry(CosAPI* client, const std::string& bucket,
                                    int max_retry_times = 60,
                                    int retry_interval_ms = 3000) {
  CosResult result;
  for (int i = 0; i < max_retry_times; ++i) {
    PutBucketReq req(bucket);
    PutBucketResp resp;
    result = client->PutBucket(req, &resp);
    if (result.IsSucc() ||
        result.GetErrorCode() != "BucketDeleteReserved") {
      return result;
    }
    std::cout << "Create bucket " << bucket << " retry " << (i + 1) << "/"
              << max_retry_times << ": " << result.GetErrorCode()
              << " (bucket is reserved after being deleted), wait "
              << retry_interval_ms << "ms" << std::endl;
    std::this_thread::sleep_for(
        std::chrono::milliseconds(retry_interval_ms));
  }
  return result;
}

}  // namespace ut_helper
}  // namespace qcloud_cos

#endif  // QCLOUD_COS_UNITTEST_BUCKET_CREATE_HELPER_H_
