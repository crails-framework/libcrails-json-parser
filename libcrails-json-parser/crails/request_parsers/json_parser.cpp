#include <boost/property_tree/json_parser.hpp>
#include "json_parser.hpp"
#include <crails/context.hpp>
#include <crails/logger.hpp>

using namespace std;
using namespace Crails;
using namespace boost::property_tree;

static constexpr const int max_depth = 256;

static bool is_too_deep(const string& body)
{
  int  depth = 0;
  bool in_string = false;

  if (body.length() > max_depth)
  {
    for (size_t i = 0 ; i < body.length() ; ++i)
    {
      const char c = body[i];

      if (in_string)
      {
        if (c == '\\')
          ++i;
        else if (c == '"')
          in_string = false;
      }
      else if (c == '"')
        in_string = true;
      else if (c == '[' || c == '{')
      {
        if (++depth > max_depth)
          return true;
      }
      else if (c == ']' || c == '}')
        --depth;
    }
  }
  return false;
}

void RequestJsonParser::operator()(Context& context, function<void(RequestParser::Status)> callback) const
{
  static const regex is_json("application/json", regex_constants::extended | regex_constants::optimize);
  const HttpRequest& request = context.connection->get_request();

  if (request.method() != HttpVerb::get && content_type_matches(request, is_json))
  {
    wait_for_body(context, [callback]()
    {
      callback(RequestParser::Stop);
    });
  }
  else
    callback(RequestParser::Continue);
}

void RequestJsonParser::body_received(Context& context, const string& body) const
{
  if (body.size() > 0)
  {
    try
    {
      if (!is_too_deep(body))
        context.params.as_data().merge(DataTree().from_json(body));
      else
        on_failure(context, "too deep");
    }
    catch (const exception& err)
    {
      on_failure(context, err.what());
    }
  }
}

void RequestJsonParser::on_failure(Context& context, const char* message) const
{
  logger << Logger::Debug << "failed to parse JSON body: " << message << Logger::endl;
  context.response.set_status_code(HttpStatus::bad_request);
  context.response.send();
}
