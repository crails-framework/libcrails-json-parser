#include <crails/server.hpp>
#include <crails/context.hpp>
#include <crails/params.hpp>
#include <crails/session_store/no_session_store.hpp>
#include <crails/request_parsers/json_parser.hpp>
#include <string>

#undef NDEBUG
#include <cassert>

struct TestServer : public Crails::Server
{
  SINGLETON_IMPLEMENTATION(TestServer, Crails::Server)
public:
  TestServer() { set_environment(Crails::Test); }
};

// Gives access to body_received, which normally runs once the body has been read
struct TestParser : public Crails::RequestJsonParser
{
  using Crails::BodyParser::body_received;
};

int main()
{
  using namespace Crails;
  using namespace std;

  SingletonInstantiator<TestServer> server;
  SingletonInstantiator<NoSessionStore::Factory> store;
  TestParser parser;

  // Merges the body into params
  {
    auto connection = make_shared<Connection>(*server, HttpRequest());
    Context context(*server, *connection);

    context.params["seeded"] = "yes";
    parser.body_received(context, R"({"name":"crails","list":[1,2,3]})");
    assert(context.params["seeded"].as<string>() == "yes");
    assert(context.params["name"].as<string>() == "crails");
    assert(context.params["list"].count() == 3);
  }

  // Ignores an empty body
  {
    auto connection = make_shared<Connection>(*server, HttpRequest());
    Context context(*server, *connection);

    parser.body_received(context, "");
    assert(context.params.as_data().count() == 0);
  }

  // Passes on GET requests and other content types
  {
    HttpRequest get_request, text_request;

    get_request.method(HttpVerb::get);
    get_request.set(HttpHeader::content_type, "application/json");
    text_request.method(HttpVerb::post);
    text_request.set(HttpHeader::content_type, "text/plain");
    for (const HttpRequest& request : {get_request, text_request})
    {
      auto connection = make_shared<Connection>(*server, request);
      Context context(*server, *connection);
      RequestParser::Status status = RequestParser::Abort;

      parser(context, [&status](RequestParser::Status value) { status = value; });
      assert(status == RequestParser::Continue);
    }
  }

  // Responds with 400 to invalid JSON
  {
    auto connection = make_shared<Connection>(*server, HttpRequest());
    Context context(*server, *connection);

    parser.body_received(context, "this is not json");
    assert(context.response.get_status_code() == HttpStatus::bad_request);
  }

  // Responds with 400 to excessively nested JSON
  {
    auto connection = make_shared<Connection>(*server, HttpRequest());
    Context context(*server, *connection);

    parser.body_received(context, string(1000000, '[') + string(1000000, ']'));
    assert(context.response.get_status_code() == HttpStatus::bad_request);
  }

  Server::cleanup();
  return 0;
}
