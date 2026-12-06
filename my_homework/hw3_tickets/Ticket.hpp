
#pragma once

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <limits>
#include <locale>

enum class Priority
{
    Low = 1,
    Medium = 2,
    High = 3
};

inline std::string priorityToString(Priority priority)
{
    switch (priority)
    {
        case Priority::Low: return "Low";
        case Priority::Medium: return "Medium";
        case Priority::High: return "High";
    }

    return "Unknown";
}

struct Ticket
{
    std::string applicant;
    std::string description;
    Priority priority = Priority::Low;
    double hours = 0.0;

    void validate() const
    {
        if (applicant.empty() || applicant.size() > 256)
            throw std::runtime_error("Invalid applicant name");

        if (description.empty() || description.size() > 4096)
            throw std::runtime_error("Invalid description");

        int p = static_cast<int>(priority);

        if (p < 1 || p > 3)
            throw std::runtime_error("Invalid priority");

        if (!std::isfinite(hours) || hours <= 0)
            throw std::runtime_error("Invalid hours");

        if (applicant.find('\n') != std::string::npos ||
            description.find('\n') != std::string::npos ||
            applicant.find('\r') != std::string::npos ||
            description.find('\r') != std::string::npos)
        {
            throw std::runtime_error("Unexpected line break");
        }
    }

    std::string serialize() const
    {
        validate();

        std::ostringstream hoursText;
        hoursText.imbue(std::locale::classic());

        hoursText << std::setprecision(
            std::numeric_limits<double>::max_digits10)
            << hours;

        std::string result;

        auto put = [&result](const std::string& field)
        {
            result += std::to_string(field.size());
            result += ':';
            result += field;
        };

        put(applicant);
        put(description);
        put(std::to_string(static_cast<int>(priority)));
        put(hoursText.str());

        return result;
    }

    static Ticket deserialize(const std::string& data)
    {
        std::size_t position = 0;

        auto get = [&]() -> std::string
        {
            auto colon = data.find(':', position);

            if (colon == std::string::npos)
                throw std::runtime_error("Invalid ticket format");

            std::string lengthText =
                data.substr(position, colon - position);

            if (lengthText.empty() ||
                lengthText.find_first_not_of("0123456789")
                    != std::string::npos)
            {
                throw std::runtime_error("Invalid field length");
            }

            std::size_t length = std::stoull(lengthText);

            position = colon + 1;

            if (length > data.size() - position)
                throw std::runtime_error("Incomplete ticket");

            std::string field =
                data.substr(position, length);

            position += length;

            return field;
        };

        Ticket ticket;

        ticket.applicant = get();
        ticket.description = get();

        std::string priorityText = get();

        if (priorityText != "1" &&
            priorityText != "2" &&
            priorityText != "3")
        {
            throw std::runtime_error("Invalid priority");
        }

        ticket.priority =
            static_cast<Priority>(std::stoi(priorityText));

        std::istringstream hoursStream(get());
        hoursStream.imbue(std::locale::classic());

        if (!(hoursStream >> ticket.hours) ||
            hoursStream.peek() != std::char_traits<char>::eof())
        {
            throw std::runtime_error("Invalid hours");
        }

        if (position != data.size())
            throw std::runtime_error("Unexpected extra data");

        ticket.validate();

        return ticket;
    }

    std::string toText() const
    {
        std::ostringstream output;

        output << "Applicant:   " << applicant << '\n'
               << "Problem:     " << description << '\n'
               << "Priority:    "
               << priorityToString(priority) << '\n'
               << "Time to fix: " << hours << " h\n";

        return output.str();
    }
};
