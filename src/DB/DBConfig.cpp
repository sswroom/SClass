#include "Stdafx.h"
#include "DB/DBConfig.h"
#include "DB/JavaDBUtil.h"
#include "DB/MSSQLConn.h"
#include "DB/PostgreSQLTCPConn.h"
#include "DB/SQLiteFile.h"
#include "Net/SSHManager.h"
#include "Net/MySQLTCPClient.h"

Optional<DB::DBTool> DB::DBConfig::LoadFromConfig(NN<Net::TCPClientFactory> clif, NN<IO::ConfigFile> cfg, Text::CString cfgCategory, NN<IO::LogTool> log, Bool continueOnConnError)
{
	Text::CStringNN logPrefix = CSTR("DB: ");
	Text::CStringNN category = cfgCategory.OrEmpty();
	NN<Text::String> sshHost;
	UInt16 sshPort;
	NN<Text::String> sshUser;
	NN<Text::String> sshPassword;
	NN<Text::String> s;
	if (cfg->GetValue(CSTR("spring.datasource.url")).SetTo(s))
	{
		return DB::JavaDBUtil::OpenJDBC(s, cfg->GetValue(CSTR("spring.datasource.username")), cfg->GetValue(CSTR("spring.datasource.password")), log, clif);
	}
	if (!cfg->GetCateValue(category, CSTR("DBType")).SetTo(s))
	{
		log->LogMessage(CSTR("DBType not found in config"), IO::LogHandler::LogLevel::Error);
		return nullptr;
	}
	NN<DB::DBTool> db;
	if (s->Equals(UTF8STRC("MSSQL")))
	{
		UInt16 port;
		NN<Text::String> serverHost;
		NN<Text::String> sPort;
		Text::String *sSSL = cfg->GetCateValue(category, CSTR("MSSQLEncrypt")).OrNull();
		NN<Text::String> database;
		NN<Text::String> userName;
		NN<Text::String> password;
		Net::SocketUtil::AddressInfo addr;
		if (!cfg->GetCateValue(category, CSTR("MSSQLHost")).SetTo(serverHost))
		{
			log->LogMessage(CSTR("MSSQLHost is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		else if (!clif->GetSocketFactory()->DNSResolveIP(serverHost->ToCString(), addr))
		{
			log->LogMessage(CSTR("MSSQLHost is not valid"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("MSSQLPort")).SetTo(sPort))
		{
			log->LogMessage(CSTR("MSSQLPort is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		else if (!sPort->ToUInt16(port) || port == 0)
		{
			log->LogMessage(CSTR("MSSQLPort is not valid"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("MSSQLDatabase")).SetTo(database) || database->leng == 0)
		{
			log->LogMessage(CSTR("MSSQLDatabase is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("MSSQLUser")).SetTo(userName) || userName->leng == 0)
		{
			log->LogMessage(CSTR("MSSQLUser is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("MSSQLPwd")).SetTo(password) || password->leng == 0)
		{
			log->LogMessage(CSTR("MSSQLPwd is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!DB::MSSQLConn::CreateDBToolTCP(serverHost->ToCString(), port, sSSL && sSSL->Equals(UTF8STRC("1")), database->ToCString(), userName->ToCString(), password->ToCString(), log, logPrefix, continueOnConnError).SetTo(db))
		{
			log->LogMessage(CSTR("Error in connecting to MSSQL database"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		return db;
	}
	else if (s->Equals(UTF8STRC("PostgreSQL")))
	{
		UInt16 port;
		NN<Text::String> serverHost;
		NN<Text::String> sPort;
		NN<Text::String> database;
		NN<Text::String> userName;
		NN<Text::String> password;
		if (!cfg->GetCateValue(category, CSTR("PSQLHost")).SetTo(serverHost))
		{
			log->LogMessage(CSTR("PSQLHost is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("PSQLPort")).SetTo(sPort))
		{
			log->LogMessage(CSTR("PSQLPort is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		else if (!sPort->ToUInt16(port) || port == 0)
		{
			log->LogMessage(CSTR("PSQLPort is not valid"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("PSQLDatabase")).SetTo(database) || database->leng == 0)
		{
			log->LogMessage(CSTR("PSQLDatabase is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("PSQLUser")).SetTo(userName) || userName->leng == 0)
		{
			log->LogMessage(CSTR("PSQLUser is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("PSQLPwd")).SetTo(password) || password->leng == 0)
		{
			log->LogMessage(CSTR("PSQLPwd is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (cfg->GetCateValue(category, CSTR("DBSSHHost")).SetTo(sshHost) && sshHost->leng > 0)
		{
			sshPort = 22;
			if (cfg->GetCateValue(category, CSTR("DBSSHPort")).SetTo(s) && !s->ToUInt16(sshPort))
			{
				log->LogMessage(CSTR("DBSSHPort is not valid"), IO::LogHandler::LogLevel::Error);
				return nullptr;
			}
			if (!cfg->GetCateValue(category, CSTR("DBSSHUser")).SetTo(sshUser))
			{
				log->LogMessage(CSTR("DBSSHUser is missing"), IO::LogHandler::LogLevel::Error);
				return nullptr;
			}
			if (cfg->GetCateValue(category, CSTR("DBSSHPassword")).SetTo(sshPassword))
			{
				NN<Net::SSHManager> ssh;
				NN<Net::SSHClient> cli;
				NN<Net::SSHForwarder> fwd;
				NEW_CLASSNN(ssh, Net::SSHManager(clif->GetSocketFactory()));
				if (ssh->IsError())
				{
					ssh.Delete();
					log->LogMessage(CSTR("Error in initializing SSH Engine"), IO::LogHandler::LogLevel::Error);
					return nullptr;
				}
				if (!ssh->CreateClient(sshHost->ToCString(), sshPort, sshUser->ToCString(), sshPassword->ToCString()).SetTo(cli))
				{
					ssh.Delete();
					log->LogMessage(CSTR("Error in initializing SSH tunnel"), IO::LogHandler::LogLevel::Error);
					return nullptr;
				}
				if (!cli->CreateForward(0, serverHost->ToCString(), port).SetTo(fwd))
				{
					cli.Delete();
					ssh.Delete();
					log->LogMessage(CSTR("Error in starting tunnel"), IO::LogHandler::LogLevel::Error);
					return nullptr;
				}
				port = fwd->GetListenPort();
				if (!DB::PostgreSQLTCPConn::CreateDBTool(clif, CSTR("127.0.0.1"), port, database->ToCString(), userName->ToCString(), password->ToCString(), log, logPrefix, continueOnConnError).SetTo(db))
				{
					cli.Delete();
					ssh.Delete();
					log->LogMessage(CSTR("Error in connecting to database"), IO::LogHandler::LogLevel::Error);
					return nullptr;
				}
				db->SetSSHTunnel(ssh, cli);
				return db;
			}
			else
			{
				log->LogMessage(CSTR("DBSSHPassword is missing"), IO::LogHandler::LogLevel::Error);
				return nullptr;
			}
		}
		else if (!DB::PostgreSQLTCPConn::CreateDBTool(clif, serverHost->ToCString(), port, database->ToCString(), userName->ToCString(), password->ToCString(), log, logPrefix, continueOnConnError).SetTo(db))
		{
			log->LogMessage(CSTR("Error in connecting to PostgreSQL database"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		return db;
	}
	else if (s->Equals(UTF8STRC("MySQL")))
	{
		NN<Text::String> serverHost;
		UInt16 port = 3306;
		NN<Text::String> database;
		NN<Text::String> userName;
		NN<Text::String> password;
		Bool utf8mb4 = false;
		if (!cfg->GetCateValue(category, CSTR("MySQLServer")).SetTo(serverHost))
		{
			log->LogMessage(CSTR("MySQLServer is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		NN<Text::String> portStr;
		if (cfg->GetCateValue(category, CSTR("MySQLPort")).SetTo(portStr))
		{
			if (!portStr->ToUInt16(port))
			{
				log->LogMessage(CSTR("Invalid MySQLPort"), IO::LogHandler::LogLevel::Error);
				return nullptr;
			}
		}
		if (!cfg->GetCateValue(category, CSTR("MySQLDatabase")).SetTo(database))
		{
			log->LogMessage(CSTR("MySQLDatabase is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("MySQLUser")).SetTo(userName))
		{
			log->LogMessage(CSTR("MySQLUser is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!cfg->GetCateValue(category, CSTR("MySQLPassword")).SetTo(password))
		{
			log->LogMessage(CSTR("MySQLPassword is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (cfg->GetCateValue(category, CSTR("MySQLUTF8MB4")).SetTo(portStr))
		{
			utf8mb4 = portStr->v[0] == 't' || portStr->v[0] == 'T' || (portStr->ToInt32() != 0);
		}
		if (!Net::MySQLTCPClient::CreateDBTool(clif, nullptr, serverHost->ToCString(), port, database->ToCString(), userName->ToCString(), password->ToCString(), log, utf8mb4, logPrefix).SetTo(db))
		{
			log->LogMessage(CSTR("Error in connecting to MySQL database"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		return db;
	}
	else if (s->Equals(UTF8STRC("SQLite")))
	{
		NN<Text::String> filePath;
		if (!cfg->GetCateValue(category, CSTR("SQLiteFile")).SetTo(filePath))
		{
			log->LogMessage(CSTR("SQLiteFile is missing"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		if (!DB::SQLiteFile::CreateDBTool(filePath, log, logPrefix).SetTo(db))
		{
			log->LogMessage(CSTR("Error in opening to SQLite database"), IO::LogHandler::LogLevel::Error);
			return nullptr;
		}
		return db;
	}
	else
	{
		log->LogMessage(CSTR("Unknown DBType in config"), IO::LogHandler::LogLevel::Error);
		return nullptr;
	}
}
