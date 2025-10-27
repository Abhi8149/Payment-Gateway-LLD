#include <bits/stdc++.h>
using namespace std;

//data structure for payment details
struct PaymentRequest{
    string sender;
    string reciever;
    double amount;
    string currency;

    PaymentRequest(const string& s, const string& r, double amt, const string&curr){
        this->sender=s;
        this->reciever=r;
        this->amount=amt;
        this->currency=curr;
    }
};

class BankingSystem{
    public:
    virtual bool processpayment(double amount)=0;
    virtual ~BankingSystem(){}
};

class PaytmBankingSystem:public BankingSystem{
    public:
    PaytmBankingSystem(){};

    bool processpayment(double amount) override{
        //80 % success rate
        int r=rand()%100;

        return r<20;
    }
};

class RazorPayBankingSystem:public BankingSystem{
    public:
    RazorPayBankingSystem(){};

    bool processpayment(double amount) override{
        //90 % success rate;
        int r=rand()%100;

        return r < 90;
    }
};

class PaymentGateway{
    private:
    BankingSystem *bs;

    public:
    PaymentGateway(){
        bs=nullptr;
    };

    virtual ~PaymentGateway(){
        delete bs;
    }

    virtual bool processpayment(PaymentRequest *request){
        if(!validate(request)){
            cout << "[PaymentGateway] Validation failed for " << request->sender << ".\n";
            return false;
        }
        if(!Initialize(request)){
            cout << "[PaymentGateway] Initialization failed for " << request->sender << ".\n";
            return false;
        }
        if(!confirmation(request)){
            cout << "[PaymentGateway] Confirmation failed for " << request->sender << ".\n";
            return false;
        }

        return true;
    }

    virtual bool validate(PaymentRequest *request)=0;
    virtual bool Initialize(PaymentRequest *request)=0;
    virtual bool confirmation(PaymentRequest *request)=0;
};


class PaytmGateway: public PaymentGateway{
    private:
    PaytmBankingSystem *paytmBank;

    public:
    PaytmGateway(){
        paytmBank=new PaytmBankingSystem();
    }

    bool validate(PaymentRequest *request) override{
        cout << "[Paytm] Validating payment for " << request->sender << ".\n";

        if (request->amount <= 0 || request->currency != "INR") {
            return false;
        }
        return true;
    }

    bool Initialize(PaymentRequest *request) override{
        cout << "[Paytm] Initiating payment of " << request->amount 
                  << " " << request->currency << " for " << request->sender << ".\n";

        return paytmBank->processpayment(request->amount);
    }

    bool confirmation(PaymentRequest *request) override{
        cout << "[Paytm] Confirmating payment for " << request->sender << ".\n";

        return true;
    }

    
};

class RazorPayGateway: public PaymentGateway{
    private:
    PaytmBankingSystem *razorpayBank;

    public:
    RazorPayGateway(){
        razorpayBank=new PaytmBankingSystem();
    }

    bool validate(PaymentRequest *request) override{
        cout << "[RazorPay] Validating payment for " << request->sender << ".\n";

        if (request->amount <= 0 || request->currency != "INR") {
            return false;
        }
        return true;
    }

    bool Initialize(PaymentRequest *request) override{
        cout << "[RazorPay] Initiating payment of " << request->amount 
                  << " " << request->currency << " for " << request->sender << ".\n";

        return razorpayBank->processpayment(request->amount);
    }

    bool confirmation(PaymentRequest *request) override{
        cout << "[RazorPay] Confirmating payment for " << request->sender << ".\n";

        return true;
    }    
};

class PaymentGatewayProxy:public PaymentGateway{
    private:
    PaymentGateway *realgateway;
    int retries;

    public:
    PaymentGatewayProxy(PaymentGateway *gateway, int r){
        realgateway=gateway;
        retries=r;
    }

    bool processpayment(PaymentRequest *request) override{
        //linear retrying
        bool result=false;
        for(int attempt=0; attempt<retries; attempt++){
            if(attempt>0){
                cout << "[Proxy] Retrying payment (attempt " << (attempt+1)
                          << ") for " << request->sender << ".\n";
            }
            result=realgateway->processpayment(request);
            if(result) break;
        }

        if(!result){
            cout << "[Proxy] Payment failed after " << (retries)
                      << " attempts for " << request->sender << ".\n";
        }
        
        return result;
    }

    bool validate(PaymentRequest *request) override{
        return realgateway->validate(request);
    }
    bool Initialize(PaymentRequest *request) override{
        return realgateway->Initialize(request);
    }
    bool confirmation(PaymentRequest *request) override{
        return realgateway->confirmation(request);
    }
};

enum class GatewayType { 
    PAYTM, 
    RAZORPAY
};

class GatewayFactory{
    private:
    static GatewayFactory instance;
    GatewayFactory() {}
    GatewayFactory(const GatewayFactory&) = delete;
    GatewayFactory& operator=(const GatewayFactory&) = delete;

    public:
    static GatewayFactory& getInstance(){
        return instance;
    }

    PaymentGateway *getGateway(GatewayType type){
        if(type==GatewayType::PAYTM){
            PaytmGateway *paytm=new PaytmGateway();
            return new PaymentGatewayProxy(paytm,3);
        }else{
            RazorPayGateway *razorpay=new RazorPayGateway();
            return new PaymentGatewayProxy(razorpay,1);
        }

    }
};

GatewayFactory GatewayFactory::instance;


class PaymentService{
    private:
    static PaymentService instance;
    PaymentGateway *gateway;

    PaymentService(){
        gateway=nullptr;
    }

    ~PaymentService(){
        delete gateway;
    }

    // Private constructor and delete copy/assignment to ensure no one can clone or reassign your singleton.
    PaymentService(const PaymentService&) = delete;
    PaymentService& operator=(const PaymentService&) = delete;
    
    public:
    static PaymentService& getInstance(){
        return instance;
    }

    void setgateway(PaymentGateway *gt){
        if(gateway) delete gateway;

        gateway=gt;
    }

    bool processpayment(PaymentRequest *request){
        if(!gateway){
            cout<<"Select a gateway first"<<"\n";
            return false;
        }

        return gateway->processpayment(request);
    }
};
PaymentService PaymentService::instance;

class PaymentController{
    private:
    static PaymentController instance;
    PaymentController(){}
    PaymentController(const PaymentController&) = delete;
    PaymentController& operator=(const PaymentController&) = delete;

    public:
    
    static PaymentController& getInstance(){
      return instance;
    }

    bool handlePayment(GatewayType type, PaymentRequest *request){
        PaymentGateway *gt=GatewayFactory::getInstance().getInstance().getGateway(type);
        PaymentService::getInstance().setgateway(gt);

        return PaymentService::getInstance().processpayment(request);
    }
};

PaymentController PaymentController::instance;

int main() {

    srand(static_cast<unsigned>(time(nullptr)));

    PaymentRequest* req1 = new PaymentRequest("Aditya", "Shubham", 1000.0, "INR");

    cout << "Processing via Paytm\n";
    cout << "------------------------------\n";
    bool res1 = PaymentController::getInstance().handlePayment(GatewayType::PAYTM, req1);
    cout << "Result: " << (res1 ? "SUCCESS" : "FAIL") << "\n";
    cout << "------------------------------\n\n";

    PaymentRequest* req2 = new PaymentRequest("Shubham", "Aditya", 500.0, "USD");

    cout << "Processing via Razorpay\n";
    cout << "------------------------------\n";
    bool res2 = PaymentController::getInstance().handlePayment(GatewayType::RAZORPAY, req2);
    cout << "Result: " << (res2 ? "SUCCESS" : "FAIL") << "\n";
    cout << "------------------------------\n";

    return 0;
}

