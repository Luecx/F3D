#include "timestamp_query.h"

namespace {

GLuint create_query() {
    GLuint id = 0;
    glCreateQueries(GL_TIMESTAMP, 1, &id);
    return id;
}

void delete_query(GLuint id) {
    glDeleteQueries(1, &id);
}

}    // namespace

TimestampQuery::TimestampQuery()
    : GLData(create_query(), delete_query) {}

void TimestampQuery::record() {
    glQueryCounter(id(), GL_TIMESTAMP);
}

bool TimestampQuery::available() const {
    GLint result = GL_FALSE;
    glGetQueryObjectiv(id(), GL_QUERY_RESULT_AVAILABLE, &result);
    return result == GL_TRUE;
}

std::uint64_t TimestampQuery::nanoseconds() const {
    GLuint64 result = 0;
    glGetQueryObjectui64v(id(), GL_QUERY_RESULT, &result);
    return result;
}
