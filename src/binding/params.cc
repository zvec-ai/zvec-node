#include "params.h"
#include <cmath>
#include <limits>
#include <utility>
#include <zvec/core/interface/constants.h>
#include "types.h"


namespace binding {


zvec::Result<zvec::IndexParams::Ptr> ParseIndexParams(
    const Napi::Value &value) {
  if (!value.IsObject()) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("Expected an object for IndexParams"));
  }

  auto obj = value.As<Napi::Object>();

  if (!obj.Has("indexType")) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Missing required argument 'indexType' in IndexParams"));
  }
  auto parsed_index_type = ParseIndexType(obj.Get("indexType"));
  if (!parsed_index_type) {
    return tl::make_unexpected(parsed_index_type.error());
  }
  auto index_type = parsed_index_type.value();

  switch (index_type) {
    case zvec::IndexType::FLAT:
      return ParseFlatIndexParams(obj);
    case zvec::IndexType::HNSW:
      return ParseHnswIndexParams(obj);
    case zvec::IndexType::HNSW_RABITQ:
      return ParseHnswRabitqIndexParams(obj);
    case zvec::IndexType::IVF:
      return ParseIVFIndexParams(obj);
    case zvec::IndexType::IVF_RABITQ:
      return ParseIvfRabitqIndexParams(obj);
    case zvec::IndexType::DISKANN:
      return ParseDiskAnnIndexParams(obj);
    case zvec::IndexType::INVERT:
      return ParseInvertIndexParams(obj);
    case zvec::IndexType::FTS:
      return ParseFtsIndexParams(obj);
    default:
      uint32_t type_val = static_cast<uint32_t>(index_type);
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Invalid index type enum value: " + std::to_string(type_val)));
  }
}


Napi::Object CreateIndexParams(Napi::Env env, zvec::IndexParams::Ptr params) {
  switch (params->type()) {
    case zvec::IndexType::FLAT:
      return CreateFlatIndexParams(env, params);
    case zvec::IndexType::HNSW:
      return CreateHnswIndexParams(env, params);
    case zvec::IndexType::HNSW_RABITQ:
      return CreateHnswRabitqIndexParams(env, params);
    case zvec::IndexType::IVF:
      return CreateIVFIndexParams(env, params);
    case zvec::IndexType::IVF_RABITQ:
      return CreateIvfRabitqIndexParams(env, params);
    case zvec::IndexType::DISKANN:
      return CreateDiskAnnIndexParams(env, params);
    case zvec::IndexType::INVERT:
      return CreateInvertIndexParams(env, params);
    case zvec::IndexType::FTS:
      return CreateFtsIndexParams(env, params);
    default:
      return Napi::Object::New(env);
  }
}


template <typename Integer>
static zvec::Result<Integer> ParseQuantizerInteger(const Napi::Value &value,
                                                   const char *key) {
  if (!value.IsNumber()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected a number for '", key, "' in 'quantizerParams'"));
  }

  const double number = value.As<Napi::Number>().DoubleValue();
  const auto min = std::numeric_limits<Integer>::lowest();
  const auto max = std::numeric_limits<Integer>::max();
  if (!std::isfinite(number) || std::trunc(number) != number || number < min ||
      number > max) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected an integer in [", min, ", ", max, "] for '", key,
        "' in 'quantizerParams'"));
  }
  return static_cast<Integer>(number);
}


zvec::Result<zvec::QuantizerParam> ParseQuantizerParams(
    const Napi::Object &obj) {
  zvec::QuantizerParam params{};
  if (!obj.Has("quantizerParams")) {
    return params;
  }

  auto value = obj.Get("quantizerParams");
  if (!value.IsObject() || value.IsArray()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected an object for 'quantizerParams'"));
  }

  auto quantizer_obj = value.As<Napi::Object>();
  if (quantizer_obj.Has("enableRotate")) {
    const auto rotate = quantizer_obj.Get("enableRotate");
    if (!rotate.IsBoolean()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'enableRotate' in 'quantizerParams'"));
    }
    params.set_enable_rotate(rotate.As<Napi::Boolean>().Value());
  }
  if (const auto field = quantizer_obj.Get("numChunk"); !field.IsUndefined()) {
    auto num_chunk = ParseQuantizerInteger<int>(field, "numChunk");
    if (!num_chunk) return tl::make_unexpected(num_chunk.error());
    params.set_num_chunk(num_chunk.value());
  }
  if (const auto field = quantizer_obj.Get("numBits"); !field.IsUndefined()) {
    auto num_bits = ParseQuantizerInteger<int>(field, "numBits");
    if (!num_bits) return tl::make_unexpected(num_bits.error());
    params.set_num_bits(num_bits.value());
  }
  if (const auto fast_scan = quantizer_obj.Get("fastScan");
      !fast_scan.IsUndefined()) {
    if (!fast_scan.IsBoolean()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'fastScan' in 'quantizerParams'"));
    }
    params.set_fast_scan(fast_scan.As<Napi::Boolean>().Value());
  }
  if (const auto field = quantizer_obj.Get("opqIter"); !field.IsUndefined()) {
    auto opq_iter = ParseQuantizerInteger<uint32_t>(field, "opqIter");
    if (!opq_iter) return tl::make_unexpected(opq_iter.error());
    params.set_opq_iter(opq_iter.value());
  }
  if (const auto field = quantizer_obj.Get("opqPqIter"); !field.IsUndefined()) {
    auto opq_pq_iter = ParseQuantizerInteger<uint32_t>(field, "opqPqIter");
    if (!opq_pq_iter) return tl::make_unexpected(opq_pq_iter.error());
    params.set_opq_pq_iter(opq_pq_iter.value());
  }
  if (const auto field = quantizer_obj.Get("totalBits"); !field.IsUndefined()) {
    auto total_bits = ParseQuantizerInteger<int>(field, "totalBits");
    if (!total_bits) return tl::make_unexpected(total_bits.error());
    params.set_total_bits(total_bits.value());
  }
  if (const auto field = quantizer_obj.Get("numClusters");
      !field.IsUndefined()) {
    auto clusters = ParseQuantizerInteger<int>(field, "numClusters");
    if (!clusters) return tl::make_unexpected(clusters.error());
    params.set_num_clusters(clusters.value());
  }
  if (const auto field = quantizer_obj.Get("sampleCount");
      !field.IsUndefined()) {
    auto samples = ParseQuantizerInteger<int>(field, "sampleCount");
    if (!samples) return tl::make_unexpected(samples.error());
    params.set_sample_count(samples.value());
  }
  if (const auto field = quantizer_obj.Get("nIters"); !field.IsUndefined()) {
    auto iters = ParseQuantizerInteger<int>(field, "nIters");
    if (!iters) return tl::make_unexpected(iters.error());
    params.set_n_iters(iters.value());
  }
  return params;
}


Napi::Object CreateQuantizerParams(Napi::Env env,
                                   const zvec::QuantizerParam &params) {
  auto obj = Napi::Object::New(env);
  obj.Set("enableRotate", params.enable_rotate());
  obj.Set("numChunk", params.num_chunk());
  obj.Set("numBits", params.num_bits());
  obj.Set("fastScan", params.fast_scan());
  obj.Set("opqIter", params.opq_iter());
  obj.Set("opqPqIter", params.opq_pq_iter());
  obj.Set("totalBits", params.total_bits());
  obj.Set("numClusters", params.num_clusters());
  obj.Set("sampleCount", params.sample_count());
  obj.Set("nIters", params.n_iters());
  return obj;
}


zvec::Result<zvec::FlatIndexParams::OPtr> ParseFlatIndexParams(
    const Napi::Object &obj) {
  zvec::MetricType metric_type{zvec::DefaultVectorIndexParams.metric_type()};
  if (obj.Has("metricType")) {
    auto parsed_metric_type = ParseMetricType(obj.Get("metricType"));
    if (parsed_metric_type) {
      metric_type = parsed_metric_type.value();
    } else {
      return tl::make_unexpected(parsed_metric_type.error());
    }
  }

  auto quantize_type = zvec::DefaultVectorIndexParams.quantize_type();
  if (obj.Has("quantizeType")) {
    auto parsed_quantize_type = ParseQuantizeType(obj.Get("quantizeType"));
    if (parsed_quantize_type) {
      quantize_type = parsed_quantize_type.value();
    } else {
      return tl::make_unexpected(parsed_quantize_type.error());
    }
  }

  auto quantizer_params = ParseQuantizerParams(obj);
  if (!quantizer_params) {
    return tl::make_unexpected(quantizer_params.error());
  }

  return std::make_shared<zvec::FlatIndexParams>(metric_type, quantize_type,
                                                 quantizer_params.value());
}


Napi::Object CreateFlatIndexParams(Napi::Env env,
                                   zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto flat_params = std::dynamic_pointer_cast<zvec::FlatIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(flat_params->type()));
  obj.Set("metricType", static_cast<uint32_t>(flat_params->metric_type()));
  obj.Set("quantizeType", static_cast<uint32_t>(flat_params->quantize_type()));
  obj.Set("quantizerParams",
          CreateQuantizerParams(env, flat_params->quantizer_param()));
  return obj;
}


zvec::Result<zvec::HnswIndexParams::OPtr> ParseHnswIndexParams(
    const Napi::Object &obj) {
  zvec::MetricType metric_type{zvec::DefaultVectorIndexParams.metric_type()};
  if (obj.Has("metricType")) {
    auto parsed_metric_type = ParseMetricType(obj.Get("metricType"));
    if (parsed_metric_type) {
      metric_type = parsed_metric_type.value();
    } else {
      return tl::make_unexpected(parsed_metric_type.error());
    }
  }

  int m{static_cast<int>(zvec::core_interface::kDefaultHnswNeighborCount)};
  if (obj.Has("m")) {
    if (obj.Get("m").IsNumber()) {
      m = obj.Get("m").As<Napi::Number>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'm'"));
    }
  }

  int ef_construction{
      static_cast<int>(zvec::core_interface::kDefaultHnswEfConstruction)};
  if (obj.Has("efConstruction")) {
    if (obj.Get("efConstruction").IsNumber()) {
      ef_construction = obj.Get("efConstruction").As<Napi::Number>();
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a number for 'efConstruction'"));
    }
  }

  const zvec::HnswIndexParams defaults(metric_type);
  auto quantize_type = defaults.quantize_type();
  if (obj.Has("quantizeType")) {
    auto parsed_quantize_type = ParseQuantizeType(obj.Get("quantizeType"));
    if (parsed_quantize_type) {
      quantize_type = parsed_quantize_type.value();
    } else {
      return tl::make_unexpected(parsed_quantize_type.error());
    }
  }

  bool use_contiguous_memory{defaults.use_contiguous_memory()};
  if (obj.Has("useContiguousMemory")) {
    if (obj.Get("useContiguousMemory").IsBoolean()) {
      use_contiguous_memory =
          obj.Get("useContiguousMemory").As<Napi::Boolean>().Value();
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'useContiguousMemory'"));
    }
  }

  auto quantizer_params = ParseQuantizerParams(obj);
  if (!quantizer_params) {
    return tl::make_unexpected(quantizer_params.error());
  }

  return std::make_shared<zvec::HnswIndexParams>(
      metric_type, m, ef_construction, quantize_type, use_contiguous_memory,
      quantizer_params.value());
}


Napi::Object CreateHnswIndexParams(Napi::Env env,
                                   zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto hnsw_params = std::dynamic_pointer_cast<zvec::HnswIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(hnsw_params->type()));
  obj.Set("metricType", static_cast<uint32_t>(hnsw_params->metric_type()));
  obj.Set("m", hnsw_params->m());
  obj.Set("efConstruction", hnsw_params->ef_construction());
  obj.Set("quantizeType", static_cast<uint32_t>(hnsw_params->quantize_type()));
  obj.Set("useContiguousMemory", hnsw_params->use_contiguous_memory());
  obj.Set("quantizerParams",
          CreateQuantizerParams(env, hnsw_params->quantizer_param()));
  return obj;
}


zvec::Result<zvec::HnswRabitqIndexParams::OPtr> ParseHnswRabitqIndexParams(
    const Napi::Object &obj) {
  zvec::MetricType metric_type{zvec::DefaultVectorIndexParams.metric_type()};
  if (obj.Has("metricType")) {
    auto parsed_metric_type = ParseMetricType(obj.Get("metricType"));
    if (parsed_metric_type) {
      metric_type = parsed_metric_type.value();
    } else {
      return tl::make_unexpected(parsed_metric_type.error());
    }
  }

  int total_bits{
      static_cast<int>(zvec::core_interface::kDefaultRabitqTotalBits)};
  if (obj.Has("totalBits")) {
    if (obj.Get("totalBits").IsNumber()) {
      total_bits = obj.Get("totalBits").As<Napi::Number>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'totalBits'"));
    }
  }

  int num_clusters{
      static_cast<int>(zvec::core_interface::kDefaultHnswRabitqNumClusters)};
  if (obj.Has("numClusters")) {
    if (obj.Get("numClusters").IsNumber()) {
      num_clusters = obj.Get("numClusters").As<Napi::Number>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'numClusters'"));
    }
  }

  int m{static_cast<int>(zvec::core_interface::kDefaultHnswNeighborCount)};
  if (obj.Has("m")) {
    if (obj.Get("m").IsNumber()) {
      m = obj.Get("m").As<Napi::Number>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'm'"));
    }
  }

  int ef_construction{
      static_cast<int>(zvec::core_interface::kDefaultHnswEfConstruction)};
  if (obj.Has("efConstruction")) {
    if (obj.Get("efConstruction").IsNumber()) {
      ef_construction = obj.Get("efConstruction").As<Napi::Number>();
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a number for 'efConstruction'"));
    }
  }

  int sample_count{
      static_cast<int>(zvec::core_interface::kDefaultRabitqSampleCount)};
  if (obj.Has("sampleCount")) {
    if (obj.Get("sampleCount").IsNumber()) {
      sample_count = obj.Get("sampleCount").As<Napi::Number>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'sampleCount'"));
    }
  }

  return std::make_shared<zvec::HnswRabitqIndexParams>(
      metric_type, total_bits, num_clusters, m, ef_construction, sample_count);
}


Napi::Object CreateHnswRabitqIndexParams(Napi::Env env,
                                         zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto rabitq_params =
      std::dynamic_pointer_cast<zvec::HnswRabitqIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(rabitq_params->type()));
  obj.Set("metricType", static_cast<uint32_t>(rabitq_params->metric_type()));
  obj.Set("totalBits", rabitq_params->total_bits());
  obj.Set("numClusters", rabitq_params->num_clusters());
  obj.Set("m", rabitq_params->m());
  obj.Set("efConstruction", rabitq_params->ef_construction());
  obj.Set("sampleCount", rabitq_params->sample_count());
  return obj;
}


zvec::Result<zvec::IVFIndexParams::OPtr> ParseIVFIndexParams(
    const Napi::Object &obj) {
  zvec::MetricType metric_type{zvec::DefaultVectorIndexParams.metric_type()};
  if (obj.Has("metricType")) {
    auto parsed_metric_type = ParseMetricType(obj.Get("metricType"));
    if (parsed_metric_type) {
      metric_type = parsed_metric_type.value();
    } else {
      return tl::make_unexpected(parsed_metric_type.error());
    }
  }

  int n_list{static_cast<int>(zvec::core_interface::kDefaultIvfNumLists)};
  if (obj.Has("nList")) {
    if (obj.Get("nList").IsNumber()) {
      n_list = obj.Get("nList").As<Napi::Number>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'nList'"));
    }
  }

  int n_iters{static_cast<int>(zvec::core_interface::kDefaultIvfNumIterations)};
  if (obj.Has("nIters")) {
    if (obj.Get("nIters").IsNumber()) {
      n_iters = obj.Get("nIters").As<Napi::Number>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'nIters'"));
    }
  }

  const bool use_soar{zvec::core_interface::kDefaultIvfUseSoar};

  auto quantize_type = zvec::IVFIndexParams(metric_type).quantize_type();
  if (obj.Has("quantizeType")) {
    auto parsed_quantize_type = ParseQuantizeType(obj.Get("quantizeType"));
    if (parsed_quantize_type) {
      quantize_type = parsed_quantize_type.value();
    } else {
      return tl::make_unexpected(parsed_quantize_type.error());
    }
  }

  auto quantizer_params = ParseQuantizerParams(obj);
  if (!quantizer_params) {
    return tl::make_unexpected(quantizer_params.error());
  }

  return std::make_shared<zvec::IVFIndexParams>(metric_type, n_list, n_iters,
                                                use_soar, quantize_type,
                                                quantizer_params.value());
}


Napi::Object CreateIVFIndexParams(Napi::Env env,
                                  zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto ivf_params = std::dynamic_pointer_cast<zvec::IVFIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(ivf_params->type()));
  obj.Set("metricType", static_cast<uint32_t>(ivf_params->metric_type()));
  obj.Set("nList", ivf_params->n_list());
  obj.Set("nIters", ivf_params->n_iters());
  obj.Set("quantizeType", static_cast<uint32_t>(ivf_params->quantize_type()));
  obj.Set("quantizerParams",
          CreateQuantizerParams(env, ivf_params->quantizer_param()));
  return obj;
}


zvec::Result<zvec::IvfRabitqIndexParams::OPtr> ParseIvfRabitqIndexParams(
    const Napi::Object &obj) {
  zvec::MetricType metric_type{zvec::DefaultVectorIndexParams.metric_type()};
  if (obj.Has("metricType")) {
    auto parsed_metric_type = ParseMetricType(obj.Get("metricType"));
    if (!parsed_metric_type) {
      return tl::make_unexpected(parsed_metric_type.error());
    }
    metric_type = parsed_metric_type.value();
  }

  int n_list{static_cast<int>(zvec::core_interface::kDefaultIvfRabitqNumLists)};
  if (obj.Has("nList")) {
    if (!obj.Get("nList").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'nList'"));
    }
    n_list = obj.Get("nList").As<Napi::Number>().Int32Value();
  }

  int total_bits{
      static_cast<int>(zvec::core_interface::kDefaultRabitqTotalBits)};
  if (obj.Has("totalBits")) {
    if (!obj.Get("totalBits").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'totalBits'"));
    }
    total_bits = obj.Get("totalBits").As<Napi::Number>().Int32Value();
  }

  int sample_count{
      static_cast<int>(zvec::core_interface::kDefaultRabitqSampleCount)};
  if (obj.Has("sampleCount")) {
    if (!obj.Get("sampleCount").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'sampleCount'"));
    }
    sample_count = obj.Get("sampleCount").As<Napi::Number>().Int32Value();
  }

  return std::make_shared<zvec::IvfRabitqIndexParams>(metric_type, n_list,
                                                      total_bits, sample_count);
}


Napi::Object CreateIvfRabitqIndexParams(Napi::Env env,
                                        zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto ivf_rabitq_params =
      std::dynamic_pointer_cast<zvec::IvfRabitqIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(ivf_rabitq_params->type()));
  obj.Set("metricType",
          static_cast<uint32_t>(ivf_rabitq_params->metric_type()));
  obj.Set("nList", ivf_rabitq_params->nlist());
  obj.Set("totalBits", ivf_rabitq_params->total_bits());
  obj.Set("sampleCount", ivf_rabitq_params->sample_count());
  return obj;
}


zvec::Result<zvec::DiskAnnIndexParams::OPtr> ParseDiskAnnIndexParams(
    const Napi::Object &obj) {
  zvec::MetricType metric_type{zvec::DefaultVectorIndexParams.metric_type()};
  if (obj.Has("metricType")) {
    auto parsed_metric_type = ParseMetricType(obj.Get("metricType"));
    if (parsed_metric_type) {
      metric_type = parsed_metric_type.value();
    } else {
      return tl::make_unexpected(parsed_metric_type.error());
    }
  }

  int max_degree{
      static_cast<int>(zvec::core_interface::kDefaultDiskAnnMaxDegree)};
  if (obj.Has("maxDegree")) {
    if (obj.Get("maxDegree").IsNumber()) {
      max_degree = obj.Get("maxDegree").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'maxDegree'"));
    }
  }

  int list_size{
      static_cast<int>(zvec::core_interface::kDefaultDiskAnnBuildListSize)};
  if (obj.Has("listSize")) {
    if (obj.Get("listSize").IsNumber()) {
      list_size = obj.Get("listSize").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'listSize'"));
    }
  }

  int pq_chunk_num{
      static_cast<int>(zvec::core_interface::kDefaultDiskAnnPqNumChunks)};
  if (obj.Has("pqChunkNum")) {
    if (obj.Get("pqChunkNum").IsNumber()) {
      pq_chunk_num = obj.Get("pqChunkNum").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'pqChunkNum'"));
    }
  }

  auto quantize_type = zvec::DiskAnnIndexParams(metric_type).quantize_type();
  if (obj.Has("quantizeType")) {
    auto parsed_quantize_type = ParseQuantizeType(obj.Get("quantizeType"));
    if (parsed_quantize_type) {
      quantize_type = parsed_quantize_type.value();
    } else {
      return tl::make_unexpected(parsed_quantize_type.error());
    }
  }

  auto quantizer_params = ParseQuantizerParams(obj);
  if (!quantizer_params) {
    return tl::make_unexpected(quantizer_params.error());
  }

  return std::make_shared<zvec::DiskAnnIndexParams>(
      metric_type, max_degree, list_size, pq_chunk_num, quantize_type,
      quantizer_params.value());
}


Napi::Object CreateDiskAnnIndexParams(Napi::Env env,
                                      zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto diskann_params =
      std::dynamic_pointer_cast<zvec::DiskAnnIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(diskann_params->type()));
  obj.Set("metricType", static_cast<uint32_t>(diskann_params->metric_type()));
  obj.Set("maxDegree", diskann_params->max_degree());
  obj.Set("listSize", diskann_params->list_size());
  obj.Set("pqChunkNum", diskann_params->pq_chunk_num());
  obj.Set("quantizeType",
          static_cast<uint32_t>(diskann_params->quantize_type()));
  obj.Set("quantizerParams",
          CreateQuantizerParams(env, diskann_params->quantizer_param()));
  return obj;
}


zvec::Result<zvec::InvertIndexParams::OPtr> ParseInvertIndexParams(
    const Napi::Object &obj) {
  const zvec::InvertIndexParams defaults;
  bool enable_range_optimization{defaults.enable_range_optimization()};
  if (obj.Has("enableRangeOptimization")) {
    if (!obj.Get("enableRangeOptimization").IsBoolean()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'enableRangeOptimization'"));
    }
    enable_range_optimization =
        obj.Get("enableRangeOptimization").As<Napi::Boolean>();
  }

  bool enable_extended_wildcard{defaults.enable_extended_wildcard()};
  if (obj.Has("enableExtendedWildcard")) {
    if (!obj.Get("enableExtendedWildcard").IsBoolean()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'enableExtendedWildcard'"));
    }
    enable_extended_wildcard =
        obj.Get("enableExtendedWildcard").As<Napi::Boolean>();
  }

  return std::make_shared<zvec::InvertIndexParams>(enable_range_optimization,
                                                   enable_extended_wildcard);
}


Napi::Object CreateInvertIndexParams(Napi::Env env,
                                     zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto invert_params =
      std::dynamic_pointer_cast<zvec::InvertIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(invert_params->type()));
  obj.Set("enableRangeOptimization",
          invert_params->enable_range_optimization());
  obj.Set("enableExtendedWildcard", invert_params->enable_extended_wildcard());
  return obj;
}


zvec::Result<std::shared_ptr<zvec::FtsIndexParams>> ParseFtsIndexParams(
    const Napi::Object &obj) {
  auto params = std::make_shared<zvec::FtsIndexParams>();
  if (obj.Has("tokenizerName")) {
    if (obj.Get("tokenizerName").IsString()) {
      params->set_tokenizer_name(
          obj.Get("tokenizerName").As<Napi::String>().Utf8Value());
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a string for 'tokenizerName'"));
    }
  }

  if (obj.Has("filters")) {
    if (!obj.Get("filters").IsArray()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected an array of strings for 'filters'"));
    }
    std::vector<std::string> filters;
    Napi::Array array = obj.Get("filters").As<Napi::Array>();
    for (uint32_t i = 0; i < array.Length(); i++) {
      auto item = array.Get(i);
      if (!item.IsString()) {
        return tl::make_unexpected(zvec::Status::InvalidArgument(
            "Expected an array of strings for 'filters'"));
      }
      filters.emplace_back(item.As<Napi::String>().Utf8Value());
    }
    params->set_filters(std::move(filters));
  }

  if (obj.Has("extraParams")) {
    if (obj.Get("extraParams").IsString()) {
      params->set_extra_params(
          obj.Get("extraParams").As<Napi::String>().Utf8Value());
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a string for 'extraParams'"));
    }
  }

  return params;
}


Napi::Object CreateFtsIndexParams(Napi::Env env,
                                  zvec::IndexParams::Ptr params) {
  auto obj = Napi::Object::New(env);
  auto fts_params = std::dynamic_pointer_cast<zvec::FtsIndexParams>(params);
  obj.Set("indexType", static_cast<uint32_t>(fts_params->type()));
  obj.Set("tokenizerName", fts_params->tokenizer_name());
  auto filters = Napi::Array::New(env, fts_params->filters().size());
  for (size_t i = 0; i < fts_params->filters().size(); i++) {
    filters.Set(i, fts_params->filters()[i]);
  }
  obj.Set("filters", filters);
  obj.Set("extraParams", fts_params->extra_params());
  return obj;
}


namespace {

zvec::Status ParseVectorToString(const Napi::Value &value,
                                 zvec::FieldSchema *schema,
                                 zvec::QueryTarget *target) {
  if (value.IsTypedArray()) {
    auto array = value.As<Napi::TypedArray>();
    auto ta_type = array.TypedArrayType();
    size_t ta_length = array.ElementLength();
    switch (schema->data_type()) {
      case zvec::DataType::VECTOR_FP16: {
        if (ta_type != napi_float32_array) {
          return zvec::Status::InvalidArgument("Expected dense vector[",
                                               schema->name(),
                                               "] to be a Float32Array");
        }
        Napi::Float32Array float32Array = array.As<Napi::Float32Array>();
        std::string buf;
        buf.resize(ta_length * sizeof(uint16_t));
        for (size_t i = 0; i < ta_length; i++) {
          zvec::ailego::Float16 val = float32Array[i];
          std::memcpy(buf.data() + (i * sizeof(uint16_t)), &val,
                      sizeof(uint16_t));
        }
        target->set_vector(std::move(buf));
        break;
      }
      case zvec::DataType::VECTOR_FP32: {
        if (ta_type != napi_float32_array) {
          return zvec::Status::InvalidArgument("Expected dense vector[",
                                               schema->name(),
                                               "] to be a Float32Array");
        }
        Napi::Float32Array float32Array = array.As<Napi::Float32Array>();
        std::string buf;
        buf.resize(ta_length * sizeof(float));
        std::memcpy(buf.data(), float32Array.Data(), ta_length * sizeof(float));
        target->set_vector(std::move(buf));
        break;
      }
      case zvec::DataType::VECTOR_INT8: {
        if (ta_type != napi_int8_array) {
          return zvec::Status::InvalidArgument(
              "Expected dense vector[", schema->name(), "] to be an Int8Array");
        }
        Napi::Int8Array int8Array = array.As<Napi::Int8Array>();
        std::string buf;
        buf.resize(ta_length * sizeof(int8_t));
        std::memcpy(buf.data(), int8Array.Data(), ta_length * sizeof(int8_t));
        target->set_vector(std::move(buf));
        break;
      }
      default: {
        return zvec::Status::InternalError(
            "Unknown data type: ", static_cast<uint32_t>(schema->data_type()));
      }
    }
  } else if (value.IsArray()) {
    auto array = value.As<Napi::Array>();
    uint32_t length = array.Length();
    switch (schema->data_type()) {
      case zvec::DataType::VECTOR_FP16: {
        std::string buf;
        buf.resize(length * sizeof(uint16_t));
        for (uint32_t i = 0; i < length; i++) {
          auto value = array.Get(i);
          if (value.IsNumber()) {
            zvec::ailego::Float16 val = value.As<Napi::Number>().FloatValue();
            std::memcpy(buf.data() + (i * sizeof(uint16_t)), &val,
                        sizeof(uint16_t));
          } else {
            return zvec::Status::InvalidArgument(
                "All elements in the vector array for '", schema->name(),
                "' must be numbers");
          }
        }
        target->set_vector(std::move(buf));
        break;
      }
      case zvec::DataType::VECTOR_FP32: {
        std::string buf;
        buf.resize(length * sizeof(float));
        for (uint32_t i = 0; i < length; i++) {
          auto value = array.Get(i);
          if (value.IsNumber()) {
            float val = value.As<Napi::Number>().FloatValue();
            std::memcpy(buf.data() + (i * sizeof(float)), &val, sizeof(float));
          } else {
            return zvec::Status::InvalidArgument(
                "All elements in the vector array for '", schema->name(),
                "' must be numbers");
          }
        }
        target->set_vector(std::move(buf));
        break;
      }
      case zvec::DataType::VECTOR_INT8: {
        std::string buf;
        buf.resize(length * sizeof(int8_t));
        for (uint32_t i = 0; i < length; i++) {
          auto value = array.Get(i);
          if (value.IsNumber()) {
            int8_t val = value.As<Napi::Number>().Int32Value();
            std::memcpy(buf.data() + (i * sizeof(int8_t)), &val,
                        sizeof(int8_t));
          } else {
            return zvec::Status::InvalidArgument(
                "All elements in the vector array for '", schema->name(),
                "' must be numbers");
          }
        }
        target->set_vector(std::move(buf));
        break;
      }
      default: {
        return zvec::Status::InternalError(
            "Unknown data type: ", static_cast<uint32_t>(schema->data_type()));
      }
    }
  } else {
    return zvec::Status::InvalidArgument("Expected dense vector[",
                                         schema->name(),
                                         "] to be an array of numbers");
  }
  return zvec::Status::OK();
}


zvec::Status ParseVectorToMap(const Napi::Value &value,
                              zvec::FieldSchema *schema,
                              zvec::QueryTarget *target) {
  if (!value.IsObject()) {
    return zvec::Status::InvalidArgument("Expected sparse vector[",
                                         schema->name(), "] to be an object");
  }
  auto obj = value.As<Napi::Object>();
  auto stringIndices = obj.GetPropertyNames();
  uint32_t length = stringIndices.Length();
  std::string indices{};
  indices.resize(length * sizeof(uint32_t));
  std::string values{};
  switch (schema->data_type()) {
    case zvec::DataType::SPARSE_VECTOR_FP32: {
      values.resize(length * sizeof(float));
      auto *indices_ptr = reinterpret_cast<uint32_t *>(indices.data());
      auto *values_ptr = reinterpret_cast<float *>(values.data());
      for (uint32_t i = 0; i < length; ++i) {
        auto stringIndex = stringIndices.Get(i).As<Napi::String>().Utf8Value();
        uint32_t index;
        try {
          unsigned long parsed_ulong = std::stoul(stringIndex);
          if (parsed_ulong > std::numeric_limits<uint32_t>::max()) {
            return zvec::Status::InvalidArgument(
                "Index '", stringIndex, "' for '", schema->name(),
                "' is out of range for uint32_t.");
          }
          index = static_cast<uint32_t>(parsed_ulong);
        } catch (const std::exception &) {
          return zvec::Status::InvalidArgument(
              "Index '", stringIndex, "' for '", schema->name(),
              "' is invalid. Only non-negative integers are allowed.");
        }
        auto vectorValue = obj.Get(stringIndex);
        if (!vectorValue.IsNumber()) {
          return zvec::Status::InvalidArgument(
              "All elements in the vector object for '", schema->name(),
              "' must be numbers");
        }
        indices_ptr[i] = index;
        values_ptr[i] = vectorValue.As<Napi::Number>().FloatValue();
      }
      target->set_sparse_vector(std::move(indices), std::move(values));
      break;
    }
    case zvec::DataType::SPARSE_VECTOR_FP16: {
      values.resize(length * sizeof(uint16_t));
      auto *indices_ptr = reinterpret_cast<uint32_t *>(indices.data());
      auto *values_ptr =
          reinterpret_cast<zvec::ailego::Float16 *>(values.data());
      for (uint32_t i = 0; i < length; ++i) {
        auto stringIndex = stringIndices.Get(i).As<Napi::String>().Utf8Value();
        uint32_t index;
        try {
          unsigned long parsed_ulong = std::stoul(stringIndex);
          if (parsed_ulong > std::numeric_limits<uint32_t>::max()) {
            return zvec::Status::InvalidArgument(
                "Index '", stringIndex, "' for '", schema->name(),
                "' is out of range for uint32_t.");
          }
          index = static_cast<uint32_t>(parsed_ulong);
        } catch (const std::exception &) {
          return zvec::Status::InvalidArgument(
              "Index '", stringIndex, "' for '", schema->name(),
              "' is invalid. Only non-negative integers are allowed.");
        }
        auto vectorValue = obj.Get(stringIndex);
        if (!vectorValue.IsNumber()) {
          return zvec::Status::InvalidArgument(
              "All elements in the vector object for '", schema->name(),
              "' must be numbers");
        }
        indices_ptr[i] = index;
        zvec::ailego::Float16 val = vectorValue.As<Napi::Number>().FloatValue();
        values_ptr[i] = val;
      }
      target->set_sparse_vector(std::move(indices), std::move(values));
      break;
    }
    default: {
      return zvec::Status::InternalError(
          "Unknown data type: ", static_cast<uint32_t>(schema->data_type()));
    }
  }
  return zvec::Status::OK();
}


zvec::Result<zvec::FtsClause> ParseFtsClause(const Napi::Value &value) {
  if (!value.IsObject()) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("Expected an object for 'fts'"));
  }

  auto obj = value.As<Napi::Object>();
  zvec::FtsClause fts_clause{};
  if (obj.Has("queryString")) {
    if (!obj.Get("queryString").IsString()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a string for 'queryString' in 'fts'"));
    }
    fts_clause.query_string_ =
        obj.Get("queryString").As<Napi::String>().Utf8Value();
  }
  if (obj.Has("matchString")) {
    if (!obj.Get("matchString").IsString()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a string for 'matchString' in 'fts'"));
    }
    fts_clause.match_string_ =
        obj.Get("matchString").As<Napi::String>().Utf8Value();
  }
  return fts_clause;
}


zvec::Result<zvec::QueryTarget> ParseQueryTarget(
    const Napi::Object &obj, zvec::CollectionSchema::Ptr schema) {
  zvec::QueryTarget target{};
  zvec::FieldSchema *field_schema{nullptr};

  if (obj.Has("fieldName")) {
    if (obj.Get("fieldName").IsString()) {
      target.field_name_ = obj.Get("fieldName").As<Napi::String>().Utf8Value();
      field_schema = schema->get_field(target.field_name_);
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a string for 'fieldName' in Query"));
    }
  }

  const bool has_vector = obj.Has("vector") &&
                          !obj.Get("vector").IsUndefined() &&
                          !obj.Get("vector").IsNull();
  const bool has_fts = obj.Has("fts") && !obj.Get("fts").IsUndefined() &&
                       !obj.Get("fts").IsNull();

  if (has_vector && has_fts) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Cannot combine 'vector' and 'fts' in a single Query"));
  }

  if (has_vector) {
    if (!field_schema) {
      if (target.field_name_.empty()) {
        return tl::make_unexpected(zvec::Status::InvalidArgument(
            "Missing required 'fieldName' when performing vector queries"));
      }
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Field '", target.field_name_, "' not found in collection schema"));
    }
    auto vector = obj.Get("vector");
    if (field_schema->is_dense_vector()) {
      if (auto s = ParseVectorToString(vector, field_schema, &target);
          !s.ok()) {
        return tl::make_unexpected(s);
      }
    } else if (field_schema->is_sparse_vector()) {
      if (auto s = ParseVectorToMap(vector, field_schema, &target); !s.ok()) {
        return tl::make_unexpected(s);
      }
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Field '", target.field_name_,
                                        "' is not a vector field and cannot be "
                                        "queried using vector operations."));
    }
  } else if (has_fts) {
    auto parsed_fts = ParseFtsClause(obj.Get("fts"));
    if (parsed_fts) {
      target.clause_ = std::move(parsed_fts.value());
    } else {
      return tl::make_unexpected(parsed_fts.error());
    }
  }

  if (obj.Has("params")) {
    auto parsed_params = ParseQueryParams(obj.Get("params"));
    if (parsed_params) {
      target.query_params_ = parsed_params.value();
    } else {
      return tl::make_unexpected(parsed_params.error());
    }
  }

  return target;
}


zvec::Status ParseCommonQueryOptions(
    const Napi::Object &obj, std::string *filter, bool *include_vector,
    std::optional<std::vector<std::string>> *output_fields) {
  if (obj.Has("filter")) {
    if (obj.Get("filter").IsString()) {
      *filter = obj.Get("filter").As<Napi::String>().Utf8Value();
    } else {
      return zvec::Status::InvalidArgument("Expected a string for 'filter'");
    }
  }
  if (obj.Has("includeVector")) {
    if (obj.Get("includeVector").IsBoolean()) {
      *include_vector = obj.Get("includeVector").As<Napi::Boolean>().Value();
    } else {
      return zvec::Status::InvalidArgument(
          "Expected a boolean for 'includeVector'");
    }
  }
  if (obj.Has("outputFields")) {
    if (!obj.Get("outputFields").IsArray()) {
      return zvec::Status::InvalidArgument(
          "Expected an array of strings for 'outputFields'");
    }
    std::vector<std::string> parsed_output_fields{};
    auto array = obj.Get("outputFields").As<Napi::Array>();
    for (uint32_t i = 0; i < array.Length(); i++) {
      if (!array.Get(i).IsString()) {
        return zvec::Status::InvalidArgument(
            "Expected an array of strings for 'outputFields'");
      }
      parsed_output_fields.push_back(
          array.Get(i).As<Napi::String>().Utf8Value());
    }
    *output_fields = std::move(parsed_output_fields);
  }
  return zvec::Status::OK();
}


zvec::Result<zvec::reranker::RerankParams> ParseRerankParams(
    const Napi::Value &value) {
  if (!value.IsObject()) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("Expected an object for 'rerank'"));
  }

  auto obj = value.As<Napi::Object>();
  if (!obj.Has("type") || !obj.Get("type").IsString()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected a string for 'type' in 'rerank'"));
  }
  std::string type = obj.Get("type").As<Napi::String>().Utf8Value();

  if (type == "rrf") {
    zvec::reranker::RrfParams params{};
    if (obj.Has("rankConstant")) {
      if (!obj.Get("rankConstant").IsNumber()) {
        return tl::make_unexpected(zvec::Status::InvalidArgument(
            "Expected a number for 'rankConstant' in 'rerank'"));
      }
      params.rank_constant =
          obj.Get("rankConstant").As<Napi::Number>().Int32Value();
    }
    return params;
  }

  if (type == "weighted") {
    if (!obj.Has("weights") || !obj.Get("weights").IsArray()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected an array of numbers for 'weights' in weighted rerank"));
    }

    std::vector<double> weights{};
    auto weights_array = obj.Get("weights").As<Napi::Array>();
    for (uint32_t i = 0; i < weights_array.Length(); i++) {
      if (!weights_array.Get(i).IsNumber()) {
        return tl::make_unexpected(zvec::Status::InvalidArgument(
            "Expected an array of numbers for 'weights' in weighted rerank"));
      }
      weights.push_back(weights_array.Get(i).As<Napi::Number>().DoubleValue());
    }
    return zvec::reranker::WeightedParams{std::move(weights)};
  }

  return tl::make_unexpected(zvec::Status::InvalidArgument(
      "Unsupported rerank type '", type, "'. Expected 'rrf' or 'weighted'"));
}


zvec::Result<int> ParsePositiveInt32(const Napi::Value &value,
                                     const char *name) {
  if (!value.IsNumber()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected a positive integer for '", name, "'"));
  }

  const double number = value.As<Napi::Number>().DoubleValue();
  if (!std::isfinite(number) || number <= 0 || std::floor(number) != number ||
      number > std::numeric_limits<int>::max()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected a positive integer for '", name, "'"));
  }
  return static_cast<int>(number);
}

}  // namespace


zvec::Result<zvec::SearchQuery> ParseSearchQuery(
    const Napi::Value &value, zvec::CollectionSchema::Ptr schema) {
  if (!value.IsObject()) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("Expected an object for Query"));
  }

  zvec::SearchQuery query{};
  auto obj = value.As<Napi::Object>();

  if (obj.Has("topk")) {
    auto topk = ParsePositiveInt32(obj.Get("topk"), "topk");
    if (!topk) {
      return tl::make_unexpected(topk.error());
    }
    query.topk_ = topk.value();
  }

  if (auto s = ParseCommonQueryOptions(
          obj, &query.filter_, &query.include_vector_, &query.output_fields_);
      !s.ok()) {
    return tl::make_unexpected(s);
  }

  auto parsed_target = ParseQueryTarget(obj, schema);
  if (parsed_target) {
    query.target_ = std::move(parsed_target.value());
  } else {
    return tl::make_unexpected(parsed_target.error());
  }

  return query;
}


zvec::Result<zvec::MultiQuery> ParseMultiQuery(
    const Napi::Value &value, zvec::CollectionSchema::Ptr schema) {
  if (!value.IsObject()) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("Expected an object for MultiQuery"));
  }

  zvec::MultiQuery query{};
  auto obj = value.As<Napi::Object>();

  if (obj.Has("topk")) {
    auto topk = ParsePositiveInt32(obj.Get("topk"), "topk");
    if (!topk) {
      return tl::make_unexpected(topk.error());
    }
    query.topk = topk.value();
  }

  if (auto s = ParseCommonQueryOptions(
          obj, &query.filter, &query.include_vector, &query.output_fields);
      !s.ok()) {
    return tl::make_unexpected(s);
  }

  if (!obj.Has("queries") || !obj.Get("queries").IsArray()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected an array of sub-queries for 'queries'"));
  }

  const auto parse_sub_query =
      [&](const Napi::Value &sub_query_value,
          uint32_t index) -> zvec::Result<zvec::SubQuery> {
    if (!sub_query_value.IsObject()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected an object for sub-query at index ", index,
          " in 'queries' array"));
    }
    auto sub_query_obj = sub_query_value.As<Napi::Object>();
    auto parsed_target = ParseQueryTarget(sub_query_obj, schema);
    if (!parsed_target) {
      return tl::make_unexpected(parsed_target.error());
    }
    zvec::SubQuery sub_query{};
    sub_query.target_ = std::move(parsed_target.value());
    if (sub_query_obj.Has("numCandidates")) {
      if (sub_query_obj.Get("numCandidates").IsNumber()) {
        sub_query.num_candidates_ =
            sub_query_obj.Get("numCandidates").As<Napi::Number>().Int32Value();
      } else {
        return tl::make_unexpected(zvec::Status::InvalidArgument(
            "Expected a number for 'numCandidates' in sub-query at index ",
            index, " in 'queries' array"));
      }
    }
    return sub_query;
  };

  auto queries = obj.Get("queries").As<Napi::Array>();
  query.queries.reserve(queries.Length());
  for (uint32_t i = 0; i < queries.Length(); i++) {
    auto parsed_sub_query = parse_sub_query(queries.Get(i), i);
    if (parsed_sub_query) {
      query.queries.push_back(std::move(parsed_sub_query.value()));
    } else {
      return tl::make_unexpected(parsed_sub_query.error());
    }
  }

  if (obj.Has("rerank")) {
    auto rerank = ParseRerankParams(obj.Get("rerank"));
    if (rerank) {
      query.rerank = std::move(rerank.value());
    } else {
      return tl::make_unexpected(rerank.error());
    }
  }

  return query;
}


zvec::Result<zvec::GroupByVectorQuery> ParseGroupByQuery(
    const Napi::Value &value, zvec::CollectionSchema::Ptr schema) {
  if (!value.IsObject()) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("Expected an object for GroupByQuery"));
  }

  auto obj = value.As<Napi::Object>();
  if (obj.Has("fts") && !obj.Get("fts").IsUndefined() &&
      !obj.Get("fts").IsNull()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "GroupByQuery does not support full-text search"));
  }
  const bool has_vector = obj.Has("vector") &&
                          !obj.Get("vector").IsUndefined() &&
                          !obj.Get("vector").IsNull();
  if (!has_vector) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("GroupByQuery requires a vector query"));
  }

  zvec::GroupByVectorQuery query{};
  auto parsed_target = ParseQueryTarget(obj, schema);
  if (!parsed_target) {
    return tl::make_unexpected(parsed_target.error());
  }
  query.target_ = std::move(parsed_target.value());

  if (!obj.Has("groupByFieldName") || !obj.Get("groupByFieldName").IsString()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected a non-empty string for 'groupByFieldName'"));
  }
  query.group_by_field_name_ =
      obj.Get("groupByFieldName").As<Napi::String>().Utf8Value();
  if (query.group_by_field_name_.empty()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected a non-empty string for 'groupByFieldName'"));
  }
  auto *group_by_field = schema->get_field(query.group_by_field_name_);
  if (!group_by_field) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Group-by field '", query.group_by_field_name_,
        "' not found in collection schema"));
  }
  if (group_by_field->is_vector_field()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Group-by field '", query.group_by_field_name_,
        "' must be a scalar field"));
  }

  const auto parse_positive_uint32 =
      [&](const char *name, uint32_t default_value) -> zvec::Result<uint32_t> {
    if (!obj.Has(name)) {
      return default_value;
    }
    auto value = obj.Get(name);
    if (!value.IsNumber()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a positive integer for '", name, "'"));
    }
    double number = value.As<Napi::Number>().DoubleValue();
    if (!std::isfinite(number) || number <= 0 || std::floor(number) != number ||
        number > std::numeric_limits<uint32_t>::max()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a positive integer for '", name, "'"));
    }
    return static_cast<uint32_t>(number);
  };

  auto group_count = parse_positive_uint32("groupCount", query.group_count_);
  if (!group_count) {
    return tl::make_unexpected(group_count.error());
  }
  query.group_count_ = group_count.value();

  auto topk_per_group =
      parse_positive_uint32("topkPerGroup", query.topk_per_group_);
  if (!topk_per_group) {
    return tl::make_unexpected(topk_per_group.error());
  }
  query.topk_per_group_ = topk_per_group.value();

  if (auto s = ParseCommonQueryOptions(
          obj, &query.filter_, &query.include_vector_, &query.output_fields_);
      !s.ok()) {
    return tl::make_unexpected(s);
  }
  return query;
}


zvec::Result<zvec::QueryParams::Ptr> ParseQueryParams(
    const Napi::Value &value) {
  if (!value.IsObject()) {
    return tl::make_unexpected(
        zvec::Status::InvalidArgument("Expected an object for QueryParams"));
  }

  auto obj = value.As<Napi::Object>();

  if (!obj.Has("indexType")) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Missing required argument 'indexType' in QueryParams"));
  }
  auto parsed_query_type = ParseIndexType(obj.Get("indexType"));
  if (!parsed_query_type) {
    return tl::make_unexpected(parsed_query_type.error());
  }
  auto query_type = parsed_query_type.value();

  switch (query_type) {
    case zvec::IndexType::FLAT:
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Flat index type is not allowed for QueryParams"));
    case zvec::IndexType::HNSW:
      return ParseHnswQueryParams(obj);
    case zvec::IndexType::HNSW_RABITQ:
      return ParseHnswRabitqQueryParams(obj);
    case zvec::IndexType::IVF:
      return ParseIVFQueryParams(obj);
    case zvec::IndexType::IVF_RABITQ:
      return ParseIvfRabitqQueryParams(obj);
    case zvec::IndexType::DISKANN:
      return ParseDiskAnnQueryParams(obj);
    case zvec::IndexType::INVERT:
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Inverted index type is not allowed for QueryParams"));
    case zvec::IndexType::FTS:
      return ParseFtsQueryParams(obj);
    default:
      uint32_t type_val = static_cast<uint32_t>(query_type);
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Invalid index type enum value: " + std::to_string(type_val)));
  }
}


zvec::Result<zvec::FlatQueryParams::Ptr> ParseFlatQueryParams(
    const Napi::Object &obj) {
  return std::make_shared<zvec::FlatQueryParams>();
}


zvec::Result<zvec::HnswQueryParams::Ptr> ParseHnswQueryParams(
    const Napi::Object &obj) {
  int ef{static_cast<int>(zvec::core_interface::kDefaultHnswEfSearch)};
  if (obj.Has("ef")) {
    if (obj.Get("ef").IsNumber()) {
      ef = obj.Get("ef").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'ef'"));
    }
  }

  float radius{zvec::core_interface::kDefaultQueryRadius};
  if (obj.Has("radius")) {
    if (obj.Get("radius").IsNumber()) {
      radius = obj.Get("radius").As<Napi::Number>().FloatValue();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'radius'"));
    }
  }

  bool is_linear{zvec::core_interface::kDefaultQueryIsLinear};
  if (obj.Has("isLinear")) {
    if (obj.Get("isLinear").IsBoolean()) {
      is_linear = obj.Get("isLinear").As<Napi::Boolean>().Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a boolean for 'isLinear'"));
    }
  }

  bool is_using_refiner{zvec::HnswQueryParams{}.is_using_refiner()};
  if (obj.Has("isUsingRefiner")) {
    if (obj.Get("isUsingRefiner").IsBoolean()) {
      is_using_refiner = obj.Get("isUsingRefiner").As<Napi::Boolean>().Value();
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'isUsingRefiner'"));
    }
  }

  float scale_factor{zvec::core_interface::kDefaultHnswRefineScaleFactor};
  if (obj.Has("scaleFactor")) {
    if (!obj.Get("scaleFactor").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'scaleFactor'"));
    }
    scale_factor = obj.Get("scaleFactor").As<Napi::Number>().FloatValue();
  }

  auto params = std::make_shared<zvec::HnswQueryParams>(ef, radius, is_linear,
                                                        is_using_refiner);
  params->set_scale_factor(scale_factor);
  return params;
}


zvec::Result<zvec::HnswRabitqQueryParams::Ptr> ParseHnswRabitqQueryParams(
    const Napi::Object &obj) {
  int ef{static_cast<int>(zvec::core_interface::kDefaultHnswEfSearch)};
  if (obj.Has("ef")) {
    if (obj.Get("ef").IsNumber()) {
      ef = obj.Get("ef").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'ef'"));
    }
  }

  float radius{zvec::core_interface::kDefaultQueryRadius};
  if (obj.Has("radius")) {
    if (obj.Get("radius").IsNumber()) {
      radius = obj.Get("radius").As<Napi::Number>().FloatValue();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'radius'"));
    }
  }

  bool is_linear{zvec::core_interface::kDefaultQueryIsLinear};
  if (obj.Has("isLinear")) {
    if (obj.Get("isLinear").IsBoolean()) {
      is_linear = obj.Get("isLinear").As<Napi::Boolean>().Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a boolean for 'isLinear'"));
    }
  }

  bool is_using_refiner{zvec::HnswRabitqQueryParams{}.is_using_refiner()};
  if (obj.Has("isUsingRefiner")) {
    if (obj.Get("isUsingRefiner").IsBoolean()) {
      is_using_refiner = obj.Get("isUsingRefiner").As<Napi::Boolean>().Value();
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'isUsingRefiner'"));
    }
  }

  float scale_factor{zvec::core_interface::kDefaultHnswRabitqRefineScaleFactor};
  if (obj.Has("scaleFactor")) {
    if (!obj.Get("scaleFactor").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'scaleFactor'"));
    }
    scale_factor = obj.Get("scaleFactor").As<Napi::Number>().FloatValue();
  }

  return std::make_shared<zvec::HnswRabitqQueryParams>(
      ef, radius, is_linear, is_using_refiner, scale_factor);
}


zvec::Result<zvec::IVFQueryParams::Ptr> ParseIVFQueryParams(
    const Napi::Object &obj) {
  int nprobe{static_cast<int>(zvec::core_interface::kDefaultIvfNumProbes)};
  if (obj.Has("nprobe")) {
    if (obj.Get("nprobe").IsNumber()) {
      nprobe = obj.Get("nprobe").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'nprobe'"));
    }
  }

  float radius{zvec::core_interface::kDefaultQueryRadius};
  if (obj.Has("radius")) {
    if (obj.Get("radius").IsNumber()) {
      radius = obj.Get("radius").As<Napi::Number>().FloatValue();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'radius'"));
    }
  }

  bool is_linear{zvec::core_interface::kDefaultQueryIsLinear};
  if (obj.Has("isLinear")) {
    if (obj.Get("isLinear").IsBoolean()) {
      is_linear = obj.Get("isLinear").As<Napi::Boolean>().Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a boolean for 'isLinear'"));
    }
  }

  bool is_using_refiner{zvec::IVFQueryParams{}.is_using_refiner()};
  if (obj.Has("isUsingRefiner")) {
    if (obj.Get("isUsingRefiner").IsBoolean()) {
      is_using_refiner = obj.Get("isUsingRefiner").As<Napi::Boolean>().Value();
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'isUsingRefiner'"));
    }
  }

  float scale_factor{zvec::core_interface::kDefaultIvfRefineScaleFactor};
  if (obj.Has("scaleFactor")) {
    if (!obj.Get("scaleFactor").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'scaleFactor'"));
    }
    scale_factor = obj.Get("scaleFactor").As<Napi::Number>().FloatValue();
  }

  auto params = std::make_shared<zvec::IVFQueryParams>(nprobe, is_using_refiner,
                                                       scale_factor);
  params->set_radius(radius);
  params->set_is_linear(is_linear);
  return params;
}


zvec::Result<zvec::IvfRabitqQueryParams::Ptr> ParseIvfRabitqQueryParams(
    const Napi::Object &obj) {
  int nprobe{
      static_cast<int>(zvec::core_interface::kDefaultIvfRabitqNumProbes)};
  if (obj.Has("nprobe")) {
    if (!obj.Get("nprobe").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'nprobe'"));
    }
    nprobe = obj.Get("nprobe").As<Napi::Number>().Int32Value();
  }

  float radius{zvec::core_interface::kDefaultQueryRadius};
  if (obj.Has("radius")) {
    if (!obj.Get("radius").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'radius'"));
    }
    radius = obj.Get("radius").As<Napi::Number>().FloatValue();
  }

  bool is_linear{zvec::core_interface::kDefaultQueryIsLinear};
  if (obj.Has("isLinear")) {
    if (!obj.Get("isLinear").IsBoolean()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a boolean for 'isLinear'"));
    }
    is_linear = obj.Get("isLinear").As<Napi::Boolean>().Value();
  }

  bool is_using_refiner{zvec::IvfRabitqQueryParams{}.is_using_refiner()};
  if (obj.Has("isUsingRefiner")) {
    if (!obj.Get("isUsingRefiner").IsBoolean()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'isUsingRefiner'"));
    }
    is_using_refiner = obj.Get("isUsingRefiner").As<Napi::Boolean>().Value();
  }

  float scale_factor{zvec::core_interface::kDefaultIvfRabitqRefineScaleFactor};
  if (obj.Has("scaleFactor")) {
    if (!obj.Get("scaleFactor").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'scaleFactor'"));
    }
    scale_factor = obj.Get("scaleFactor").As<Napi::Number>().FloatValue();
  }

  return std::make_shared<zvec::IvfRabitqQueryParams>(
      nprobe, radius, is_linear, is_using_refiner, scale_factor);
}


zvec::Result<zvec::DiskAnnQueryParams::Ptr> ParseDiskAnnQueryParams(
    const Napi::Object &obj) {
  int list_size{
      static_cast<int>(zvec::core_interface::kDefaultDiskAnnSearchListSize)};
  if (obj.Has("listSize")) {
    if (obj.Get("listSize").IsNumber()) {
      list_size = obj.Get("listSize").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'listSize'"));
    }
  }

  float radius{zvec::core_interface::kDefaultQueryRadius};
  if (obj.Has("radius")) {
    if (!obj.Get("radius").IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'radius'"));
    }
    radius = obj.Get("radius").As<Napi::Number>().FloatValue();
  }

  bool is_linear{zvec::core_interface::kDefaultQueryIsLinear};
  if (obj.Has("isLinear")) {
    if (!obj.Get("isLinear").IsBoolean()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a boolean for 'isLinear'"));
    }
    is_linear = obj.Get("isLinear").As<Napi::Boolean>().Value();
  }

  bool is_using_refiner{zvec::DiskAnnQueryParams{}.is_using_refiner()};
  if (obj.Has("isUsingRefiner")) {
    if (!obj.Get("isUsingRefiner").IsBoolean()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'isUsingRefiner'"));
    }
    is_using_refiner = obj.Get("isUsingRefiner").As<Napi::Boolean>().Value();
  }

  auto params = std::make_shared<zvec::DiskAnnQueryParams>(list_size);
  params->set_radius(radius);
  params->set_is_linear(is_linear);
  params->set_is_using_refiner(is_using_refiner);
  const auto scale_factor = obj.Get("scaleFactor");
  if (!scale_factor.IsUndefined()) {
    if (!scale_factor.IsNumber()) {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'scaleFactor'"));
    }
    params->set_scale_factor(scale_factor.As<Napi::Number>().FloatValue());
  }
  return params;
}


zvec::Result<zvec::FtsQueryParams::Ptr> ParseFtsQueryParams(
    const Napi::Object &obj) {
  auto params = std::make_shared<zvec::FtsQueryParams>();
  if (obj.Has("defaultOperator")) {
    if (obj.Get("defaultOperator").IsString()) {
      params->set_default_operator(
          obj.Get("defaultOperator").As<Napi::String>().Utf8Value());
    } else {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a string for 'defaultOperator'"));
    }
  }
  return params;
}


zvec::Result<zvec::CollectionOptions> ParseCollectionOptions(
    const Napi::Object &obj) {
  zvec::CollectionOptions options{};
  if (obj.Has("readOnly")) {
    if (obj.Get("readOnly").IsBoolean()) {
      options.read_only_ = obj.Get("readOnly").As<Napi::Boolean>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a boolean for 'readOnly'"));
    }
  }

  if (obj.Has("enableMMAP")) {
    if (obj.Get("enableMMAP").IsBoolean()) {
      options.enable_mmap_ = obj.Get("enableMMAP").As<Napi::Boolean>();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a boolean for 'enableMMAP'"));
    }
  }

  return options;
}


Napi::Object CreateCollectionOptions(Napi::Env env,
                                     zvec::CollectionOptions options) {
  auto obj = Napi::Object::New(env);
  obj.Set("readOnly", Napi::Boolean::New(env, options.read_only_));
  obj.Set("enableMMAP", Napi::Boolean::New(env, options.enable_mmap_));
  return obj;
}


zvec::Result<zvec::IteratorOptions> ParseIteratorOptions(
    const Napi::Value &value) {
  zvec::IteratorOptions options{};
  if (value.IsUndefined()) {
    return options;
  }
  if (!value.IsObject() || value.IsNull() || value.IsArray()) {
    return tl::make_unexpected(zvec::Status::InvalidArgument(
        "Expected an object for IteratorOptions"));
  }

  auto obj = value.As<Napi::Object>();
  if (obj.Has("outputFields") && !obj.Get("outputFields").IsUndefined()) {
    auto value = obj.Get("outputFields");
    if (!value.IsArray()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected an array of strings for 'outputFields'"));
    }
    std::vector<std::string> output_fields;
    auto array = value.As<Napi::Array>();
    output_fields.reserve(array.Length());
    for (uint32_t i = 0; i < array.Length(); ++i) {
      if (!array.Get(i).IsString()) {
        return tl::make_unexpected(zvec::Status::InvalidArgument(
            "Expected an array of strings for 'outputFields'"));
      }
      output_fields.push_back(array.Get(i).As<Napi::String>().Utf8Value());
    }
    options.output_fields_ = std::move(output_fields);
  }

  if (obj.Has("includeVector") && !obj.Get("includeVector").IsUndefined()) {
    auto value = obj.Get("includeVector");
    if (!value.IsBoolean()) {
      return tl::make_unexpected(zvec::Status::InvalidArgument(
          "Expected a boolean for 'includeVector'"));
    }
    options.include_vector_ = value.As<Napi::Boolean>().Value();
  }
  return options;
}


zvec::Result<zvec::AddColumnOptions> ParseAddColumnOptions(
    const Napi::Object &obj) {
  zvec::AddColumnOptions options{};
  if (obj.Has("concurrency")) {
    if (obj.Get("concurrency").IsNumber()) {
      options.concurrency_ =
          obj.Get("concurrency").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'concurrency'"));
    }
  }

  return options;
}


zvec::Result<zvec::AlterColumnOptions> ParseAlterColumnOptions(
    const Napi::Object &obj) {
  zvec::AlterColumnOptions options{};
  if (obj.Has("concurrency")) {
    if (obj.Get("concurrency").IsNumber()) {
      options.concurrency_ =
          obj.Get("concurrency").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'concurrency'"));
    }
  }

  return options;
}


zvec::Result<zvec::CreateIndexOptions> ParseCreateIndexOptions(
    const Napi::Object &obj) {
  zvec::CreateIndexOptions options{};
  if (obj.Has("concurrency")) {
    if (obj.Get("concurrency").IsNumber()) {
      options.concurrency_ =
          obj.Get("concurrency").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'concurrency'"));
    }
  }

  return options;
}


zvec::Result<zvec::OptimizeOptions> ParseOptimizeOptions(
    const Napi::Object &obj) {
  zvec::OptimizeOptions options{};
  if (obj.Has("concurrency")) {
    if (obj.Get("concurrency").IsNumber()) {
      options.concurrency_ =
          obj.Get("concurrency").As<Napi::Number>().Int32Value();
    } else {
      return tl::make_unexpected(
          zvec::Status::InvalidArgument("Expected a number for 'concurrency'"));
    }
  }

  return options;
}


}  // namespace binding
