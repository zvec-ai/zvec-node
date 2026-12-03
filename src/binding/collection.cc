#include "collection.h"
#include <optional>
#include "async_workers.h"
#include "doc.h"
#include "doc_iterator.h"
#include "params.h"
#include "schema.h"
#include "types.h"


namespace binding {


Napi::Object CreateAndOpenCollection(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  auto constructors = get_constructors(env);
  if (!constructors) {
    return Napi::Object::New(env);
  }
  auto length = info.Length();

  if (length < 2 || length > 3) {
    ThrowIfNotOk(env,
                 zvec::Status::InvalidArgument(
                     "CreateAndOpen() expects 2 to 3 arguments: (path: string, "
                     "schema: CollectionSchema, options?: CollectionOptions)"));
    return Napi::Object::New(env);
  }

  if (!info[0].IsString()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "CreateAndOpen(): argument 'path' must be a string"));
    return Napi::Object::New(env);
  }
  std::string path = info[0].As<Napi::String>().Utf8Value();

  if (!info[1].IsObject()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "CreateAndOpen(): argument 'schema' must be a "
                          "CollectionSchema object"));
    return Napi::Object::New(env);
  }
  Napi::Object schemaObj = info[1].As<Napi::Object>();
  if (!schemaObj.InstanceOf(
          constructors->collectionSchemaConstructor.Value())) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "CreateAndOpen(): argument 'schema' must be a "
                          "CollectionSchema object"));
    return Napi::Object::New(env);
  }
  auto collectionSchema = CollectionSchema::Unwrap(schemaObj);
  if (!collectionSchema) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "CreateAndOpen(): argument 'schema' must be a "
                          "CollectionSchema object"));
    return Napi::Object::New(env);
  }

  auto options{zvec::CollectionOptions{}};
  if (length > 2) {
    if (!info[2].IsObject()) {
      ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                            "CreateAndOpen(): argument 'options' must be a "
                            "CollectionOptions object"));
      return Napi::Object::New(env);
    }
    auto parsed_options = ParseCollectionOptions(info[2].As<Napi::Object>());
    if (parsed_options) {
      options = parsed_options.value();
    } else {
      ThrowIfNotOk(env, parsed_options.error());
      return Napi::Object::New(env);
    }
  }

  auto collection = zvec::Collection::CreateAndOpen(
      path, *(collectionSchema->get_wrapped()), options);
  if (collection) {
    Napi::Object obj = constructors->collectionConstructor.New(
        {Napi::External<void>::New(env, kInternalConstructionMarker)});
    auto returned_collection = Collection::Unwrap(obj);
    returned_collection->set_wrapped(env, collection.value());
    return obj;
  } else {
    ThrowIfNotOk(env, collection.error());
    return Napi::Object::New(env);
  }
}


Napi::Object OpenCollection(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  auto constructors = get_constructors(env);
  if (!constructors) {
    return Napi::Object::New(env);
  }
  auto length = info.Length();

  if (length < 1 || length > 2) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Open() expects 1 to 2 arguments: (path: string, "
                          "options?: CollectionOptions)"));
    return Napi::Object::New(env);
  }

  if (!info[0].IsString()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Open(): argument 'path' must be a string"));
    return Napi::Object::New(env);
  }
  std::string path = info[0].As<Napi::String>().Utf8Value();

  auto options{zvec::CollectionOptions{}};
  if (length > 1) {
    if (!info[1].IsObject()) {
      ThrowIfNotOk(
          env,
          zvec::Status::InvalidArgument(
              "Open(): argument 'options' must be a CollectionOptions object"));
      return Napi::Object::New(env);
    }
    auto parsed_options = ParseCollectionOptions(info[1].As<Napi::Object>());
    if (parsed_options) {
      options = parsed_options.value();
    } else {
      ThrowIfNotOk(env, parsed_options.error());
      return Napi::Object::New(env);
    }
  }

  auto collection = zvec::Collection::Open(path, options);
  if (collection) {
    Napi::Object obj = constructors->collectionConstructor.New(
        {Napi::External<void>::New(env, kInternalConstructionMarker)});
    auto returned_collection = Collection::Unwrap(obj);
    returned_collection->set_wrapped(env, collection.value());
    return obj;
  } else {
    ThrowIfNotOk(env, collection.error());
    return Napi::Object::New(env);
  }
}


Napi::Object Collection::Init(Napi::Env env, Napi::Object exports,
                              AddonConstructors *ctors) {
  Napi::Function func = DefineClass(
      env, "Collection",
      {
          InstanceAccessor("path", &Collection::Path, nullptr),
          InstanceAccessor("schema", &Collection::Schema, nullptr),
          InstanceAccessor("options", &Collection::Options, nullptr),
          InstanceAccessor("stats", &Collection::Stats, nullptr),
          InstanceMethod("insertSync", &Collection::Insert),
          InstanceMethod("upsertSync", &Collection::Upsert),
          InstanceMethod("updateSync", &Collection::Update),
          InstanceMethod("deleteSync", &Collection::Delete),
          InstanceMethod("deleteByFilterSync", &Collection::DeleteByFilter),
          InstanceMethod("deleteByFilter", &Collection::DeleteByFilterAsync),
          InstanceMethod("querySync", &Collection::Query),
          InstanceMethod("query", &Collection::QueryAsync),
          InstanceMethod("multiQuerySync", &Collection::MultiQuery),
          InstanceMethod("multiQuery", &Collection::MultiQueryAsync),
          InstanceMethod("groupByQuerySync", &Collection::GroupByQuery),
          InstanceMethod("groupByQuery", &Collection::GroupByQueryAsync),
          InstanceMethod("fetchSync", &Collection::Fetch),
          InstanceMethod("iterDocsSync", &Collection::IterDocs),
          InstanceMethod("optimizeSync", &Collection::Optimize),
          InstanceMethod("optimize", &Collection::OptimizeAsync),
          InstanceMethod("closeSync", &Collection::Close),
          InstanceMethod("destroySync", &Collection::Destroy),
          InstanceMethod("addColumnSync", &Collection::AddColumn),
          InstanceMethod("dropColumnSync", &Collection::DropColumn),
          InstanceMethod("alterColumnSync", &Collection::AlterColumn),
          InstanceMethod("createIndexSync", &Collection::CreateIndex),
          InstanceMethod("dropIndexSync", &Collection::DropIndex),
      });

  ctors->collectionConstructor = Napi::Persistent(func);
  exports.Set("Collection", func);
  exports.Set("createAndOpen",
              Napi::Function::New(env, CreateAndOpenCollection));
  exports.Set("open", Napi::Function::New(env, OpenCollection));
  return exports;
}


Collection::Collection(const Napi::CallbackInfo &info)
    : Napi::ObjectWrap<Collection>(info) {
  Napi::Env env = info.Env();
  bool called_from_internal = (info.Length() == 1 && info[0].IsExternal() &&
                               info[0].As<Napi::External<void>>().Data() ==
                                   kInternalConstructionMarker);
  if (!called_from_internal) {
    ThrowIfNotOk(env, zvec::Status::PermissionDenied(
                          "Direct instantiation of Collection is not allowed. "
                          "Please use appropriate factory functions like "
                          "'CreateAndOpen()' or 'Open()'"));
  }
}


zvec::Collection::Ptr Collection::get_wrapped_collection() {
  return collection_;
}


zvec::CollectionSchema::Ptr Collection::get_wrapped_schema() {
  return schema_;
}


void Collection::set_wrapped(Napi::Env &env, zvec::Collection::Ptr collection) {
  set_wrapped_collection(collection);
  set_wrapped_schema(env);
}


void Collection::set_wrapped_collection(zvec::Collection::Ptr collection) {
  collection_ = collection;
}


void Collection::set_wrapped_schema(Napi::Env &env) {
  if (auto schema = collection_->schema(); schema) {
    schema_ = std::make_shared<zvec::CollectionSchema>(schema.value());
  } else {
    ThrowIfNotOk(env, schema.error());
  }
}


bool Collection::ThrowIfClosed(Napi::Env &env) {
  if (collection_) {
    return false;
  } else {
    ThrowIfNotOk(env, zvec::Status(zvec::StatusCode::FAILED_PRECONDITION,
                                   "Collection is closed"));
    return true;
  }
}


Napi::Value Collection::Path(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (auto path = collection_->path(); path) {
    return Napi::String::New(env, path.value());
  } else {
    ThrowIfNotOk(env, path.error());
    return env.Undefined();
  }
}


Napi::Value Collection::Schema(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (auto schema = collection_->schema(); schema) {
    auto constructors = get_constructors(env);
    if (!constructors) {
      return env.Undefined();
    }
    Napi::Object obj = constructors->collectionSchemaConstructor.New(
        {Napi::External<void>::New(env, kInternalConstructionMarker)});
    auto returned_schema = CollectionSchema::Unwrap(obj);
    returned_schema->set_wrapped(
        std::make_shared<zvec::CollectionSchema>(schema.value()));
    return obj;
  } else {
    ThrowIfNotOk(env, schema.error());
    return env.Undefined();
  }
}


Napi::Value Collection::Options(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (auto options = collection_->options(); options) {
    return CreateCollectionOptions(env, options.value());
  } else {
    ThrowIfNotOk(env, options.error());
    return env.Undefined();
  }
}


Napi::Value Collection::Stats(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (auto stats = collection_->stats(); stats) {
    auto obj = Napi::Object::New(env);
    obj.Set("docCount", stats.value().doc_count);
    auto indexCompleteness = Napi::Object::New(env);
    for (const auto &pair : stats.value().index_completeness) {
      indexCompleteness.Set(pair.first, pair.second);
    }
    obj.Set("indexCompleteness", indexCompleteness);
    return obj;
  } else {
    ThrowIfNotOk(env, stats.error());
    return env.Undefined();
  }
}


Napi::Value Collection::Insert(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument(
                 "Collection.insert(): Expected exactly 1 argument. "
                 "Argument must be a Doc object or an array of Doc objects."));
    return env.Undefined();
  }

  std::vector<zvec::Doc> docs{};

  if (info[0].IsArray()) {
    Napi::Array docArray = info[0].As<Napi::Array>();
    uint32_t length = docArray.Length();
    docs.reserve(length);
    for (uint32_t i = 0; i < length; i++) {
      auto parsed_doc = ParseDoc(docArray.Get(i), get_wrapped_schema());
      if (!parsed_doc) {
        ThrowIfNotOk(env, parsed_doc.error());
        return env.Undefined();
      }
      docs.emplace_back(std::move(parsed_doc.value()));
    }
    auto res = collection_->insert(docs);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      Napi::Array statusArray = Napi::Array::New(env);
      for (size_t i = 0; i < statuses.size(); i++) {
        statusArray.Set(i, CreateStatusObject(env, statuses[i]));
      }
      return statusArray;
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  } else {
    auto parsed_doc = ParseDoc(info[0], get_wrapped_schema());
    if (!parsed_doc) {
      ThrowIfNotOk(env, parsed_doc.error());
      return env.Undefined();
    }
    docs.emplace_back(std::move(parsed_doc.value()));
    auto res = collection_->insert(docs);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      return CreateStatusObject(env, statuses[0]);
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  }
}


Napi::Value Collection::Upsert(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument(
                 "Collection.upsert(): Expected exactly 1 argument. "
                 "Argument must be a Doc object or an array of Doc objects."));
    return env.Undefined();
  }

  std::vector<zvec::Doc> docs{};

  if (info[0].IsArray()) {
    Napi::Array docArray = info[0].As<Napi::Array>();
    uint32_t length = docArray.Length();
    docs.reserve(length);
    for (uint32_t i = 0; i < length; i++) {
      auto parsed_doc = ParseDoc(docArray.Get(i), get_wrapped_schema());
      if (!parsed_doc) {
        ThrowIfNotOk(env, parsed_doc.error());
        return env.Undefined();
      }
      docs.emplace_back(std::move(parsed_doc.value()));
    }
    auto res = collection_->upsert(docs);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      Napi::Array statusArray = Napi::Array::New(env);
      for (size_t i = 0; i < statuses.size(); i++) {
        statusArray.Set(i, CreateStatusObject(env, statuses[i]));
      }
      return statusArray;
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  } else {
    auto parsed_doc = ParseDoc(info[0], get_wrapped_schema());
    if (!parsed_doc) {
      ThrowIfNotOk(env, parsed_doc.error());
      return env.Undefined();
    }
    docs.emplace_back(std::move(parsed_doc.value()));
    auto res = collection_->upsert(docs);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      return CreateStatusObject(env, statuses[0]);
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  }
}


Napi::Value Collection::Update(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument(
                 "Collection.update(): Expected exactly 1 argument. "
                 "Argument must be a Doc object or an array of Doc objects."));
    return env.Undefined();
  }

  std::vector<zvec::Doc> docs{};

  if (info[0].IsArray()) {
    Napi::Array docArray = info[0].As<Napi::Array>();
    uint32_t length = docArray.Length();
    docs.reserve(length);
    for (uint32_t i = 0; i < length; i++) {
      auto parsed_doc = ParseDoc(docArray.Get(i), get_wrapped_schema());
      if (!parsed_doc) {
        ThrowIfNotOk(env, parsed_doc.error());
        return env.Undefined();
      }
      docs.emplace_back(std::move(parsed_doc.value()));
    }
    auto res = collection_->update(docs);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      Napi::Array statusArray = Napi::Array::New(env);
      for (size_t i = 0; i < statuses.size(); i++) {
        statusArray.Set(i, CreateStatusObject(env, statuses[i]));
      }
      return statusArray;
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  } else {
    auto parsed_doc = ParseDoc(info[0], get_wrapped_schema());
    if (!parsed_doc) {
      ThrowIfNotOk(env, parsed_doc.error());
      return env.Undefined();
    }
    docs.emplace_back(std::move(parsed_doc.value()));
    auto res = collection_->update(docs);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      return CreateStatusObject(env, statuses[0]);
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  }
}


Napi::Value Collection::Delete(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument(
                 "Collection.delete(): Expected exactly 1 argument. "
                 "Argument must be an id string or an array of id strings."));
    return env.Undefined();
  }

  std::vector<std::string> pks{};

  if (info[0].IsArray()) {
    Napi::Array pkArray = info[0].As<Napi::Array>();
    uint32_t length = pkArray.Length();
    pks.reserve(length);
    for (uint32_t i = 0; i < length; i++) {
      if (pkArray.Get(i).IsString()) {
        pks.emplace_back(pkArray.Get(i).As<Napi::String>().Utf8Value());
      } else {
        ThrowIfNotOk(env,
                     zvec::Status::InvalidArgument("Expected a string for id"));
        return env.Undefined();
      }
    }
    auto res = collection_->delete_(pks);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      Napi::Array statusArray = Napi::Array::New(env);
      for (size_t i = 0; i < statuses.size(); i++) {
        statusArray.Set(i, CreateStatusObject(env, statuses[i]));
      }
      return statusArray;
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  } else {
    if (info[0].IsString()) {
      pks.emplace_back(info[0].As<Napi::String>().Utf8Value());
    } else {
      ThrowIfNotOk(env,
                   zvec::Status::InvalidArgument("Expected a string for id"));
      return env.Undefined();
    }
    auto res = collection_->delete_(pks);
    if (res) {
      const zvec::WriteResults &statuses = res.value();
      return CreateStatusObject(env, statuses[0]);
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  }
}


Napi::Value Collection::DeleteByFilter(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1 || !info[0].IsString()) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument(
                 "Collection.deleteByFilter(): Expected exactly 1 argument. "
                 "Argument must be a string"));
    return env.Undefined();
  }
  auto s =
      collection_->delete_by_filter(info[0].As<Napi::String>().Utf8Value());
  return CreateStatusObject(env, s);
}


Napi::Value Collection::DeleteByFilterAsync(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  auto deferred = Napi::Promise::Deferred::New(env);
  if (info.Length() != 1 || !info[0].IsString()) {
    RejectIfNotOk(
        env,
        zvec::Status::InvalidArgument(
            "Collection.deleteByFilter(): Expected exactly 1 argument. "
            "Argument must be a string"),
        deferred);
    return deferred.Promise();
  }
  std::string filter = info[0].As<Napi::String>().Utf8Value();
  auto *worker =
      new DeleteByFilterWorker(env, collection_, std::move(filter), deferred);
  worker->Queue();
  return deferred.Promise();
}


Napi::Value Collection::Query(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.querySync(): Expected exactly 1 "
                          "argument. Argument must be a Query object"));
    return env.Undefined();
  }

  if (auto parsed_query = ParseSearchQuery(info[0], get_wrapped_schema());
      parsed_query) {
    auto res = collection_->query(parsed_query.value());
    if (res) {
      Napi::Array array = Napi::Array::New(env);
      const zvec::DocPtrList &doc_list = res.value();
      for (size_t i = 0; i < doc_list.size(); i++) {
        array.Set(i, CreateDoc(env, get_wrapped_schema(), doc_list[i]));
      }
      return array;
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  } else {
    ThrowIfNotOk(env, parsed_query.error());
    return env.Undefined();
  }
}


Napi::Value Collection::QueryAsync(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  auto deferred = Napi::Promise::Deferred::New(env);
  if (info.Length() != 1) {
    RejectIfNotOk(env,
                  zvec::Status::InvalidArgument(
                      "Collection.query(): Expected exactly 1 argument. "
                      "Argument must be a Query object"),
                  deferred);
    return deferred.Promise();
  }

  if (auto parsed_query = ParseSearchQuery(info[0], get_wrapped_schema());
      parsed_query) {
    auto *worker = new QueryWorker(env, collection_,
                                   std::move(parsed_query.value()), deferred);
    worker->Queue();
    return deferred.Promise();
  } else {
    RejectIfNotOk(env, parsed_query.error(), deferred);
    return deferred.Promise();
  }
}


Napi::Value Collection::MultiQuery(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument(
                 "Collection.multiQuerySync(): Expected exactly 1 argument. "
                 "Argument must be a MultiQuery object"));
    return env.Undefined();
  }

  if (auto parsed_query = ParseMultiQuery(info[0], get_wrapped_schema());
      parsed_query) {
    auto res = collection_->query(parsed_query.value());
    if (res) {
      Napi::Array array = Napi::Array::New(env);
      const zvec::DocPtrList &doc_list = res.value();
      for (size_t i = 0; i < doc_list.size(); i++) {
        array.Set(i, CreateDoc(env, get_wrapped_schema(), doc_list[i]));
      }
      return array;
    } else {
      ThrowIfNotOk(env, res.error());
      return env.Undefined();
    }
  } else {
    ThrowIfNotOk(env, parsed_query.error());
    return env.Undefined();
  }
}


Napi::Value Collection::MultiQueryAsync(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  auto deferred = Napi::Promise::Deferred::New(env);
  if (info.Length() != 1) {
    RejectIfNotOk(env,
                  zvec::Status::InvalidArgument(
                      "Collection.multiQuery(): Expected exactly 1 argument. "
                      "Argument must be a MultiQuery object"),
                  deferred);
    return deferred.Promise();
  }

  if (auto parsed_query = ParseMultiQuery(info[0], get_wrapped_schema());
      parsed_query) {
    auto *worker = new QueryWorker(env, collection_,
                                   std::move(parsed_query.value()), deferred);
    worker->Queue();
    return deferred.Promise();
  } else {
    RejectIfNotOk(env, parsed_query.error(), deferred);
    return deferred.Promise();
  }
}


Napi::Value Collection::GroupByQuery(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.groupByQuerySync(): Expected exactly 1 "
                          "argument. Argument must be a GroupByQuery object"));
    return env.Undefined();
  }

  auto parsed_query = ParseGroupByQuery(info[0], get_wrapped_schema());
  if (!parsed_query) {
    ThrowIfNotOk(env, parsed_query.error());
    return env.Undefined();
  }
  auto res = collection_->group_by_query(parsed_query.value());
  if (!res) {
    ThrowIfNotOk(env, res.error());
    return env.Undefined();
  }
  return CreateGroupResults(env, get_wrapped_schema(), res.value());
}


Napi::Value Collection::GroupByQueryAsync(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  auto deferred = Napi::Promise::Deferred::New(env);
  if (info.Length() != 1) {
    RejectIfNotOk(env,
                  zvec::Status::InvalidArgument(
                      "Collection.groupByQuery(): Expected exactly 1 argument. "
                      "Argument must be a GroupByQuery object"),
                  deferred);
    return deferred.Promise();
  }

  auto parsed_query = ParseGroupByQuery(info[0], get_wrapped_schema());
  if (!parsed_query) {
    RejectIfNotOk(env, parsed_query.error(), deferred);
    return deferred.Promise();
  }
  auto *worker =
      new GroupByQueryWorker(env, collection_, get_wrapped_schema(),
                             std::move(parsed_query.value()), deferred);
  worker->Queue();
  return deferred.Promise();
}


Napi::Value Collection::Fetch(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1 ||
      !(info[0].IsObject() || info[0].IsString() || info[0].IsArray())) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.fetch(): Expected exactly 1 argument: "
                          "(ids: string | string[]) or "
                          "({ ids: string | string[], outputFields?: string[], "
                          "includeVector?: boolean })."));
    return env.Undefined();
  }

  std::vector<std::string> pks{};
  std::optional<std::vector<std::string>> output_fields{};
  std::optional<bool> include_vector;

  auto parse_ids = [&](const Napi::Value &ids) -> bool {
    if (ids.IsArray()) {
      Napi::Array pkArray = ids.As<Napi::Array>();
      uint32_t length = pkArray.Length();
      pks.reserve(length);
      for (uint32_t i = 0; i < length; i++) {
        const auto id = pkArray.Get(i);
        if (id.IsString()) {
          pks.emplace_back(id.As<Napi::String>().Utf8Value());
        } else {
          ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                                "Collection.fetch(): Expected a string or "
                                "array of strings for 'ids'"));
          return false;
        }
      }
      return true;
    }
    if (ids.IsString()) {
      pks.emplace_back(ids.As<Napi::String>().Utf8Value());
      return true;
    }
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.fetch(): Expected a string or array of "
                          "strings for 'ids'"));
    return false;
  };

  if (info[0].IsString() || info[0].IsArray()) {
    if (!parse_ids(info[0])) return env.Undefined();
  } else {
    auto obj = info[0].As<Napi::Object>();
    if (!obj.Has("ids")) {
      ThrowIfNotOk(env,
                   zvec::Status::InvalidArgument(
                       "Collection.fetch(): Missing required argument 'ids'"));
      return env.Undefined();
    }
    const auto projection =
        obj.Has("outputFields") ? obj.Get("outputFields") : env.Undefined();
    if (!projection.IsUndefined()) {
      if (!projection.IsArray()) {
        ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                              "Collection.fetch(): argument 'outputFields' "
                              "must be an array of strings"));
        return env.Undefined();
      }
      std::vector<std::string> fields{};
      auto array = projection.As<Napi::Array>();
      const auto length = array.Length();
      fields.reserve(length);
      for (uint32_t i = 0; i < length; i++) {
        auto item = array.Get(i);
        if (!item.IsString()) {
          ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                                "Collection.fetch(): Expected an array of "
                                "strings for 'outputFields'"));
          return env.Undefined();
        }
        fields.emplace_back(item.As<Napi::String>().Utf8Value());
      }
      output_fields = std::move(fields);
    }
    if (obj.Has("includeVector")) {
      const auto value = obj.Get("includeVector");
      if (value.IsBoolean()) {
        include_vector = value.As<Napi::Boolean>().Value();
      } else if (!value.IsUndefined()) {
        ThrowIfNotOk(
            env,
            zvec::Status::InvalidArgument(
                "Collection.fetch(): Expected a boolean for 'includeVector'"));
        return env.Undefined();
      }
    }

    if (!parse_ids(obj.Get("ids"))) return env.Undefined();
  }

  if (ThrowIfClosed(env)) return env.Undefined();
  auto res = include_vector.has_value()
                 ? collection_->fetch(pks, output_fields, *include_vector)
                 : collection_->fetch(pks, output_fields);

  if (res) {
    Napi::Object obj = Napi::Object::New(env);
    const zvec::DocPtrMap &map = res.value();
    for (const auto &pair : map) {
      if (!pair.second) {
        continue;
      }
      obj.Set(pair.first, CreateDoc(env, get_wrapped_schema(), pair.second));
    }
    return obj;
  } else {
    ThrowIfNotOk(env, res.error());
    return env.Undefined();
  }
}


Napi::Value Collection::IterDocs(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() > 1) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.iterDocsSync(): Expected 0 to 1 "
                          "argument. Argument must be an IteratorOptions "
                          "object."));
    return env.Undefined();
  }

  auto options = zvec::IteratorOptions{};
  if (info.Length() == 1) {
    auto parsed_options = ParseIteratorOptions(info[0]);
    if (!parsed_options) {
      ThrowIfNotOk(env, parsed_options.error());
      return env.Undefined();
    }
    options = std::move(parsed_options.value());
  }

  auto iterator = collection_->create_iterator(options);
  if (!iterator) {
    ThrowIfNotOk(env, iterator.error());
    return env.Undefined();
  }

  auto constructors = get_constructors(env);
  if (!constructors) {
    return env.Undefined();
  }
  auto obj = constructors->docIteratorConstructor.New(
      {Napi::External<void>::New(env, kInternalConstructionMarker)});
  auto wrapped_iterator = DocIterator::Unwrap(obj);
  wrapped_iterator->set_wrapped(std::move(iterator.value()), collection_,
                                schema_);
  return obj;
}


Napi::Value Collection::Optimize(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() > 1) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.optimize(): Expected 0 to 1 argument. "
                          "Argument must be an OptimizeOptions object."));
    return env.Undefined();
  }
  auto options{zvec::OptimizeOptions{}};
  if (info.Length() == 1) {
    if (!info[0].IsObject()) {
      ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                            "Collection.optimize(): Expected 0 to 1 argument. "
                            "Argument must be an OptimizeOptions object."));
      return env.Undefined();
    }
    auto parsed_options = ParseOptimizeOptions(info[0].As<Napi::Object>());
    if (parsed_options) {
      options = parsed_options.value();
    } else {
      ThrowIfNotOk(env, parsed_options.error());
      return env.Undefined();
    }
  }
  ThrowIfNotOk(env, collection_->optimize(options));
  return env.Undefined();
}


Napi::Value Collection::OptimizeAsync(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  auto deferred = Napi::Promise::Deferred::New(env);
  if (info.Length() > 1) {
    RejectIfNotOk(env,
                  zvec::Status::InvalidArgument(
                      "Collection.optimize(): Expected 0 to 1 argument. "
                      "Argument must be an OptimizeOptions object."),
                  deferred);
    return deferred.Promise();
  }
  auto options{zvec::OptimizeOptions{}};
  if (info.Length() == 1) {
    if (!info[0].IsObject()) {
      RejectIfNotOk(env,
                    zvec::Status::InvalidArgument(
                        "Collection.optimize(): Expected 0 to 1 argument. "
                        "Argument must be an OptimizeOptions object."),
                    deferred);
      return deferred.Promise();
    }
    auto parsed_options = ParseOptimizeOptions(info[0].As<Napi::Object>());
    if (parsed_options) {
      options = parsed_options.value();
    } else {
      RejectIfNotOk(env, parsed_options.error(), deferred);
      return deferred.Promise();
    }
  }
  auto *worker = new OptimizeWorker(env, collection_, options, deferred);
  worker->Queue();
  return deferred.Promise();
}


Napi::Value Collection::Close(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 0) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.close(): Expected no argument"));
    return env.Undefined();
  }
  auto status = collection_->close();
  if (!status.ok()) {
    ThrowIfNotOk(env, status);
    return env.Undefined();
  }
  collection_.reset();
  schema_.reset();
  return env.Undefined();
}


Napi::Value Collection::Destroy(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 0) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.destroy(): Expected no argument"));
    return env.Undefined();
  }
  auto status = collection_->destroy();
  if (!status.ok()) {
    ThrowIfNotOk(env, status);
    return env.Undefined();
  }
  collection_.reset();
  schema_.reset();
  return env.Undefined();
}


Napi::Value Collection::AddColumn(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1 || !info[0].IsObject()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.addColumn(): Expected exactly 1 "
                          "argument. Argument must be an object."));
    return env.Undefined();
  }
  auto obj = info[0].As<Napi::Object>();

  if (!obj.Has("fieldSchema")) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Missing required argument 'fieldSchema' in "
                          "Collection.addColumn()"));
    return env.Undefined();
  }
  auto parsed_field_schema = ParseFieldSchema(obj.Get("fieldSchema"));
  if (!parsed_field_schema) {
    ThrowIfNotOk(env, parsed_field_schema.error());
    return env.Undefined();
  }
  std::string expression{};
  if (obj.Has("expression")) {
    if (obj.Get("expression").IsString()) {
      expression = obj.Get("expression").As<Napi::String>().Utf8Value();
    } else {
      ThrowIfNotOk(
          env, zvec::Status::InvalidArgument("Collection.addColumn(): argument "
                                             "'expression' must be a string"));
      return env.Undefined();
    }
  }
  zvec::AddColumnOptions options{};
  if (obj.Has("options")) {
    const auto value = obj.Get("options");
    if (value.IsObject()) {
      auto parsed_options = ParseAddColumnOptions(value.As<Napi::Object>());
      if (parsed_options) {
        options = parsed_options.value();
      } else {
        ThrowIfNotOk(env, parsed_options.error());
        return env.Undefined();
      }
    } else {
      ThrowIfNotOk(
          env,
          zvec::Status::InvalidArgument(
              "Collection.addColumn(): argument 'options' must be an object"));
      return env.Undefined();
    }
  }
  if (ThrowIfClosed(env)) return env.Undefined();
  ThrowIfNotOk(env, collection_->add_column(parsed_field_schema.value(),
                                            expression, options));
  set_wrapped_schema(env);
  return env.Undefined();
}


Napi::Value Collection::DropColumn(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1 || !info[0].IsString()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.dropColumn(): Expected exactly 1 "
                          "argument. Argument must be a string."));
    return env.Undefined();
  }
  auto field_name = info[0].As<Napi::String>().Utf8Value();
  ThrowIfNotOk(env, collection_->drop_column(field_name));
  set_wrapped_schema(env);
  return env.Undefined();
}


Napi::Value Collection::AlterColumn(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1 || !info[0].IsObject()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.alterColumn(): Expected exactly 1 "
                          "argument. Argument must be an object."));
    return env.Undefined();
  }
  auto obj = info[0].As<Napi::Object>();

  if (!obj.Has("columnName")) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Missing required argument 'columnName' in "
                          "Collection.alterColumn()"));
    return env.Undefined();
  }
  if (!obj.Get("columnName").IsString()) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument("Collection.alterColumn(): argument "
                                           "'columnName' must be a string"));
    return env.Undefined();
  }
  std::string column_name =
      obj.Get("columnName").As<Napi::String>().Utf8Value();

  std::string new_column_name{""};
  if (obj.Has("newColumnName")) {
    if (obj.Get("newColumnName").IsString()) {
      new_column_name = obj.Get("newColumnName").As<Napi::String>().Utf8Value();
    } else {
      ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                            "Collection.alterColumn(): argument "
                            "'newColumnName' must be a string"));
      return env.Undefined();
    }
  }

  zvec::FieldSchema::Ptr field_schema{nullptr};
  if (obj.Has("fieldSchema")) {
    auto parsed_field_schema = ParseFieldSchema(obj.Get("fieldSchema"));
    if (parsed_field_schema) {
      field_schema = parsed_field_schema.value();
    } else {
      ThrowIfNotOk(env, parsed_field_schema.error());
      return env.Undefined();
    }
  }

  zvec::AlterColumnOptions options{};
  if (obj.Has("options")) {
    const auto value = obj.Get("options");
    if (value.IsObject()) {
      auto parsed_options = ParseAlterColumnOptions(value.As<Napi::Object>());
      if (parsed_options) {
        options = parsed_options.value();
      } else {
        ThrowIfNotOk(env, parsed_options.error());
        return env.Undefined();
      }
    } else {
      ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                            "Collection.alterColumn(): argument 'options' must "
                            "be an object"));
      return env.Undefined();
    }
  }

  if (new_column_name.empty() && !field_schema) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.alterColumn(): either 'newColumnName' or "
                          "'fieldSchema' must be provided"));
  } else if (!new_column_name.empty() && field_schema) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.alterColumn(): 'newColumnName' and "
                          "'fieldSchema' are mutually exclusive"));
  } else {
    if (ThrowIfClosed(env)) return env.Undefined();
    ThrowIfNotOk(env, collection_->alter_column(column_name, new_column_name,
                                                field_schema, options));
    set_wrapped_schema(env);
  }
  return env.Undefined();
}


Napi::Value Collection::CreateIndex(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1 || !info[0].IsObject()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.createIndex(): Expected exactly 1 "
                          "argument. Argument must be an object."));
    return env.Undefined();
  }
  auto obj = info[0].As<Napi::Object>();

  if (!obj.Has("fieldName")) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Missing required argument 'fieldName' in "
                          "Collection.createIndex()"));
    return env.Undefined();
  }
  if (!obj.Get("fieldName").IsString()) {
    ThrowIfNotOk(
        env, zvec::Status::InvalidArgument("Collection.createIndex(): argument "
                                           "'fieldName' must be a string"));
    return env.Undefined();
  }
  auto field_name = obj.Get("fieldName").As<Napi::String>().Utf8Value();

  if (!obj.Has("indexParams")) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Missing required argument 'indexParams' in "
                          "Collection.createIndex()"));
    return env.Undefined();
  }
  auto parsed_index_params = ParseIndexParams(obj.Get("indexParams"));
  if (!parsed_index_params) {
    ThrowIfNotOk(env, parsed_index_params.error());
    return env.Undefined();
  }

  auto options{zvec::CreateIndexOptions{}};
  if (obj.Has("indexOptions")) {
    if (obj.Get("indexOptions").IsObject()) {
      auto parsed_options =
          ParseCreateIndexOptions(obj.Get("indexOptions").As<Napi::Object>());
      if (parsed_options) {
        options = parsed_options.value();
      } else {
        ThrowIfNotOk(env, parsed_options.error());
        return env.Undefined();
      }
    } else {
      ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                            "Collection.createIndex(): argument 'indexOptions' "
                            "must be an object"));
      return env.Undefined();
    }
  }

  ThrowIfNotOk(env, collection_->create_index(
                        field_name, parsed_index_params.value(), options));
  set_wrapped_schema(env);
  return env.Undefined();
}


Napi::Value Collection::DropIndex(const Napi::CallbackInfo &info) {
  Napi::Env env = info.Env();
  if (ThrowIfClosed(env)) return env.Undefined();
  if (info.Length() != 1 || !info[0].IsString()) {
    ThrowIfNotOk(env, zvec::Status::InvalidArgument(
                          "Collection.dropIndex(): Expected exactly 1 "
                          "argument. Argument must be a string."));
    return env.Undefined();
  }
  auto field_name = info[0].As<Napi::String>().Utf8Value();
  ThrowIfNotOk(env, collection_->drop_index(field_name));
  set_wrapped_schema(env);
  return env.Undefined();
}


}  // namespace binding
